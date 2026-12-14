/* SPDX-License-Identifier: GPL-3.0-or-later
 * Extracted from the verified S3 iq_sdr_prepare_tx / rf_timing_probe path.
 * Preserve vendor RF bring-up; the three explicit NCO clears are essential.
 */
/* Adapted from whstudio123/esp32-iq-tx cf88cb6. The second bank and
 * timed switch below are experimental, not part of the validated driver. */
#include "radio.h"
#include "esp_cpu.h"
#include "freertos/FreeRTOS.h"
#include "esp_check.h"
#include "esp_phy_cert_test.h"
#include "esp_phy_init.h"
#include "esp_private/periph_ctrl.h"
#include "esp_rom_sys.h"
#include "esp_wifi.h"
#include "heap_memory_layout.h"
#include "soc/periph_defs.h"
#include "soc/soc.h"

#define SRAM_BASE 0x3fcc0000u
#define SRAM_END 0x3fce0000u
#define OWNER 0x600c101cu
#define ADC 0x60033d5cu
#define PLAY 0x60033d64u
SOC_RESERVE_MEMORY_REGION(SRAM_BASE, SRAM_END, iq_tx_s3_sram);

extern void rom_pbus_debugmode(void), rom_pbus_workmode(void);
extern void rom_pbus_xpd_tx_on(unsigned, unsigned), rom_pbus_xpd_tx_off(void);
extern void rom_pbus_xpd_rx_off(void);
extern void rom_set_txclk_en(unsigned), rom_set_rxclk_en(unsigned), rom_dac_rate_set(unsigned);
extern void rom_loopback_mode_en(unsigned), rom_set_loopback_gain(unsigned, unsigned, unsigned);
extern void force_txon_mode(unsigned, unsigned, unsigned), stop_tx_tone(unsigned);
extern void set_chanfreq(unsigned, unsigned);

static uint32_t owner_idle;
static portMUX_TYPE play_lock = portMUX_INITIALIZER_UNLOCKED;
#ifdef CONFIG_PM_ENABLE
#error "Disable dynamic frequency scaling"
#endif
_Static_assert(CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ == 240,
               "requires a fixed 240 MHz CPU");
static inline void fence(void)
{
    __asm__ volatile("memw" ::: "memory");
}
static esp_err_t stop(void)
{
    REG_WRITE(PLAY, 0);
    REG_WRITE(ADC, 0);
    stop_tx_tone(0);
    force_txon_mode(0, 0, 0);
    rom_loopback_mode_en(0);
    rom_pbus_xpd_tx_off();
    rom_pbus_xpd_rx_off();
    rom_set_txclk_en(0);
    rom_set_rxclk_en(0);
    rom_pbus_workmode();
    REG_WRITE(OWNER, owner_idle);
    fence();
    return ESP_OK;
}

esp_err_t radio_init(void)
{
    wifi_init_config_t wifi = WIFI_INIT_CONFIG_DEFAULT();
    wifi.nvs_enable = false;
    wifi.static_rx_buf_num = 4;
    wifi.dynamic_rx_buf_num = 8;
    wifi.dynamic_tx_buf_num = 8;
    ESP_RETURN_ON_ERROR(esp_wifi_init(&wifi), "iq_tx", "Wi-Fi init");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), "iq_tx", "storage");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), "iq_tx", "mode");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), "iq_tx", "start");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), "iq_tx", "power save");
    ESP_RETURN_ON_ERROR(esp_wifi_stop(), "iq_tx", "stop");
    ESP_RETURN_ON_ERROR(esp_wifi_deinit(), "iq_tx", "deinit");
    esp_wifi_power_domain_on();
    periph_module_enable(PERIPH_WIFI_MODULE);
    esp_phy_enable(PHY_MODEM_WIFI);
    esp_phy_rftest_config(1);
    esp_phy_rftest_init();
    esp_phy_tx_contin_en(false);
    esp_phy_cbw40m_en(false);
    owner_idle = REG_READ(OWNER) & ~15u;
    return stop();
}

volatile uint32_t *radio_bank(unsigned second)
{
    return (volatile uint32_t *)(second ? SRAM_BASE : 0x3fcd0000u);
}

static void IRAM_ATTR play_once(void)
{
    const uint32_t control = LOOP_SAMPLES | BIT(19);
    portENTER_CRITICAL(&play_lock);
    REG_WRITE(OWNER, owner_idle | 4u);
    REG_WRITE(PLAY, control);
    fence();
    REG_WRITE(PLAY, control | BIT(31));
    fence();
    uint32_t start = esp_cpu_get_cycle_count();
    while ((uint32_t)(esp_cpu_get_cycle_count() - start) < SWITCH_US * 240u) {}
    REG_WRITE(OWNER, owner_idle | 2u);
    fence();
    while ((uint32_t)(esp_cpu_get_cycle_count() - start) < STOP_US * 240u) {}
    REG_WRITE(PLAY, 0);
    fence();
    portEXIT_CRITICAL(&play_lock);
}

esp_err_t radio_burst(unsigned channel)
{
    if (channel != 8 && channel != 4) return ESP_ERR_INVALID_ARG;
    const unsigned dac_clock = 1;
    fence();
    set_chanfreq(2412 + 5 * (channel - 1), 0);
    stop_tx_tone(0);
    rom_pbus_debugmode();
    rom_set_txclk_en(1);
    rom_dac_rate_set(dac_clock);
    rom_pbus_xpd_tx_on(0, 128);
    rom_set_rxclk_en(1);
    rom_set_loopback_gain(0, 0x104, 128);
    rom_loopback_mode_en(1);
    force_txon_mode(1, 0, 10);
    esp_rom_delay_us(20);
    rom_loopback_mode_en(0);
    esp_phy_wifi_tx_tone(1, channel, 120);
    rom_set_txclk_en(1);
    rom_set_rxclk_en(0);
    rom_dac_rate_set(dac_clock);
    REG_CLR_BIT(0x60006040, BIT(18));
    REG_CLR_BIT(0x60006044, BIT(18));
    REG_CLR_BIT(0x6000604c, BIT(18));
    REG_WRITE(ADC, 0);
    REG_WRITE(PLAY, 0);
    play_once();
    return stop();
}
