// SPDX-License-Identifier: GPL-3.0-or-later
// Based on ESP-IDF examples/network/sta2eth/main/usb_ncm_iface.c (CC0-1.0).
#include <stdlib.h>
#include <string.h>
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_defaults.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"
#include "tinyusb_net.h"
#include "tusb.h"

static esp_netif_t *nic;
static esp_err_t receive(void *data, uint16_t len, void *ctx)
{
    if (!len || len > 1518) return ESP_ERR_INVALID_SIZE;
    void *copy = malloc(len);
    if (!copy) return ESP_ERR_NO_MEM;
    memcpy(copy, data, len);
    return esp_netif_receive(nic, copy, len, NULL);
}

static void release(void *ctx, void *data) { free(data); }
static esp_err_t transmit(void *ctx, void *data, size_t len)
{
    if (len > 1518) return ESP_ERR_INVALID_SIZE;
    return tinyusb_net_send_sync(data, len, NULL, pdMS_TO_TICKS(50));
}

bool usb_online(void) { return tud_mounted() && !tud_suspended(); }

void network_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    // DHCP is listening before USB enumeration. Do not offer a default gateway.
    const esp_netif_ip_info_t ip = {
        .ip.addr = ESP_IP4TOADDR(192,168,18,1),
        .netmask.addr = ESP_IP4TOADDR(255,255,255,0)
    };
    const esp_netif_inherent_config_t base = {
        .flags = ESP_NETIF_DHCP_SERVER | ESP_NETIF_FLAG_AUTOUP,
        .ip_info = &ip, .if_key = "RB18_USB", .if_desc = "RB18", .route_prio = 10
    };
    const esp_netif_driver_ifconfig_t driver = {
        .handle = &nic, .transmit = transmit, .driver_free_rx_buffer = release
    };
    const esp_netif_config_t net = {
        .base = &base, .driver = &driver, .stack = ESP_NETIF_NETSTACK_DEFAULT_ETH
    };
    nic = esp_netif_new(&net);
    ESP_ERROR_CHECK(nic ? ESP_OK : ESP_ERR_NO_MEM);
    uint8_t mac[] = {0x02, 0x18, 0x24, 0x46, 0x01, 0x01};
    ESP_ERROR_CHECK(esp_netif_set_mac(nic, mac));
    esp_netif_action_start(nic, NULL, 0, NULL);
    esp_netif_dhcp_status_t dhcp;
    ESP_ERROR_CHECK(esp_netif_dhcps_get_status(nic, &dhcp));
    if (dhcp != ESP_NETIF_DHCP_STARTED) ESP_ERROR_CHECK(esp_netif_dhcps_start(nic));

    const tinyusb_config_t config = TINYUSB_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(tinyusb_driver_install(&config));
    const tinyusb_net_config_t ncm = {
        .mac_addr = {0x02, 0x18, 0x24, 0x46, 0x01, 0x02},
        .on_recv_callback = receive
    };
    ESP_ERROR_CHECK(tinyusb_net_init(&ncm));
}
