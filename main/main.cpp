// SPDX-License-Identifier: GPL-3.0-or-later
#include "control.hpp"
#include "wave.hpp"
#include "radio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_timer.h"

namespace {
using namespace rastar;
Control control;
Lines lines;
bool initialized = false;
bool fault = false;

void reply(std::string_view text) {
    // Backpressure on USB must never postpone a stop.
    usb_serial_jtag_write_bytes(text.data(), text.size(), 0);
}

void command(std::string_view line) {
    const auto now = esp_timer_get_time();
    control.tick(now, usb_serial_jtag_is_connected());
    if (line == "STATUS") {
        reply(fault ? "FAULT\n" : control.stopping() ? "STOPPING\n" :
              control.armed() ? "ARMED\n" : "SAFE\n");
        return;
    }
    if (line == "STOP") {
        control.stop();
        reply("OK STOP\n");
        return;
    }
    const bool probe = line == "TEST 2446" || line == "TEST 2426";
    if (!fault && !control.armed() && !control.stopping() &&
        (probe || line == "ARM 2446" || line == "ARM 2426")) {
        // First RF/PHY call happens only on an explicit ARM or TEST.
        if (!initialized) {
            initialized = radio_init() == ESP_OK;
            fault = !initialized;
        }
        const auto band = line.ends_with("2446") ? Band::high : Band::low;
        if (initialized && usb_serial_jtag_is_connected() &&
            control.arm(band, esp_timer_get_time(), probe)) {
            reply(probe ? "OK TEST\n" : "OK ARM\n");
            return;
        }
    } else if (!fault && control.drive(parse_go(line), now)) {
        reply("OK GO\n");
        return;
    }
    control.stop();
    reply(fault ? "FAULT\n" : "ERR\n");
}

void service_radio() {
    static const Modulator mod;
    static int loaded = -1;
    static Band last_band = Band::high;
    if (fault) return;
    const int value = control.due(esp_timer_get_time(), usb_serial_jtag_is_connected());
    if (value < 0) return;
    if (value != loaded || control.band != last_band) {
        mod.load(frame(value, control.band), radio_bank(0), radio_bank(1));
        loaded = value;
        last_band = control.band;
    }
    control.tick(esp_timer_get_time(), usb_serial_jtag_is_connected());
    if (value && !control.armed()) return;
    if (radio_burst(unsigned(control.band)) != ESP_OK) {
        control.stop();
        fault = true;
        reply("FAULT\n");
    }
}
} // namespace

extern "C" void app_main() {
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    char buf[64];
    for (;;) {
        int n = usb_serial_jtag_read_bytes(buf, sizeof buf, pdMS_TO_TICKS(2));
        const bool connected = usb_serial_jtag_is_connected();
        control.tick(esp_timer_get_time(), connected);
        if (!connected) lines.clear();
        else for (int i = 0; i < n; ++i) lines.feed(buf[i], command);
        service_radio();
    }
}
