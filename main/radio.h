// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "timing.h"
esp_err_t radio_init(void);
volatile uint32_t *radio_bank(unsigned second);
esp_err_t radio_burst(unsigned channel);
#ifdef __cplusplus
}
#endif
