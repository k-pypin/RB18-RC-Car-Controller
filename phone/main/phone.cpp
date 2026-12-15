// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstring>
#include <cstdio>
#include "remote.hpp"
#include "wave.hpp"
#include "radio.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void network_start();
extern "C" bool usb_online();
extern const char index_html[] asm("_binary_index_html_start");

namespace {
using namespace rastar;
Remote remote;
struct Counters {
    unsigned high = 0, low = 0, errors = 0;
} counters;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
struct Lock {
    Lock() { portENTER_CRITICAL(&mux); }
    ~Lock() { portEXIT_CRITICAL(&mux); }
};

esp_err_t page(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");
    httpd_resp_set_hdr(req, "Content-Security-Policy",
                       "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; "
                       "connect-src 'self' ws://192.168.18.1; frame-ancestors 'none'; base-uri 'none'");
    return httpd_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);
}

void closed(void *arg) {
    Lock lock;
    remote.disconnect(int(reinterpret_cast<intptr_t>(arg)) - 1);
}

esp_err_t socket_command(httpd_req_t *req) {
    const int fd = httpd_req_to_sockfd(req);
    if (req->method == HTTP_GET) {
        char origin[48]{};
        if (httpd_req_get_hdr_value_str(req, "Origin", origin, sizeof origin) != ESP_OK ||
            std::strcmp(origin, "http://192.168.18.1") != 0)
            return ESP_FAIL;
        const int no_delay = 1;
        if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay)) != 0)
            return ESP_FAIL;
        req->sess_ctx = reinterpret_cast<void *>(intptr_t(fd + 1));
        req->free_ctx = closed;
        return ESP_OK;
    }
    if (!req->sess_ctx) return ESP_FAIL;
    uint8_t buf[12]{};
    httpd_ws_frame_t packet{};
    packet.payload = buf;
    if (httpd_ws_recv_frame(req, &packet, sizeof buf) != ESP_OK ||
        packet.type != HTTPD_WS_TYPE_TEXT || !packet.final || !packet.len) return ESP_FAIL;
    std::string_view message(reinterpret_cast<const char *>(buf), packet.len);
    std::string_view answer;
    {
        Lock lock;
        answer = remote.input(fd, message, esp_timer_get_time());
    }
    packet.len = answer.size();
    std::memcpy(buf, answer.data(), answer.size());
    return httpd_ws_send_frame(req, &packet);
}

esp_err_t stats(httpd_req_t *req) {
    Counters snapshot;
    {
        Lock lock;
        snapshot = counters;
    }
    char json[96];
    std::snprintf(json, sizeof json, R"({"high":%u,"low":%u,"errors":%u})",
                  snapshot.high, snapshot.low, snapshot.errors);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

void serve() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 5120;
    config.max_open_sockets = 4;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 2;
    config.send_wait_timeout = 2;
    httpd_handle_t server = nullptr;
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    httpd_uri_t root{};
    root.uri = "/";
    root.method = HTTP_GET;
    root.handler = page;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &root));
    httpd_uri_t info{};
    info.uri = "/stats";
    info.method = HTTP_GET;
    info.handler = stats;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &info));
    httpd_uri_t ws{};
    ws.uri = "/control";
    ws.method = HTTP_GET;
    ws.is_websocket = true;
    ws.handler = socket_command;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &ws));
}

void service() {
    static const Modulator mod;
    static int loaded = -1;
    Band band = Band::high;
    bool init;
    int value;
    {
        Lock lock;
        value = remote.due(esp_timer_get_time(), usb_online(), &band);
        init = remote.needs_init();
    }
    if (init) {
        const bool ok = radio_init() == ESP_OK;
        Lock lock;
        if (!ok) ++counters.errors;
        remote.initialized(ok);
        return;
    }
    if (value < 0) return;
    const int key = value + (band == Band::low ? 16 : 0);
    if (key != loaded) {
        mod.load(frame(value, band), radio_bank(0), radio_bank(1));
        loaded = key;
    }
    {
        Lock lock;
        if (!remote.current(value, esp_timer_get_time(), usb_online())) return;
    }
    const auto result = radio_burst(unsigned(band));
    Lock lock;
    if (result == ESP_OK) {
        ++(band == Band::high ? counters.high : counters.low);
    } else {
        ++counters.errors;
        remote.fault();
    }
}
} // namespace

extern "C" void app_main() {
    network_start();
    serve();
    vTaskPrioritySet(nullptr, 6);
    for (;;) {
        service();
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}
