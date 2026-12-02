#ifndef DRV_BATTERY_H
#define DRV_BATTERY_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"
#include "pet_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Battery Monitor Driver (ADC + Voltage Divider)
 * ============================================================================ */

typedef void (*battery_low_cb_t)(float voltage, void* user_ctx);
typedef void (*battery_critical_cb_t)(float voltage, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_battery_init(void);
esp_err_t drv_battery_deinit(void);

/* ============================================================================
 * Reading
 * ============================================================================ */

esp_err_t drv_battery_read(pet_battery_state_t* state);
esp_err_t drv_battery_read_voltage(float* voltage);
esp_err_t drv_battery_read_percentage(uint8_t* percentage);

/* ============================================================================
 * Callbacks
 * ============================================================================ */

esp_err_t drv_battery_set_low_callback(battery_low_cb_t callback, void* user_ctx);
esp_err_t drv_battery_set_critical_callback(battery_critical_cb_t callback, void* user_ctx);
esp_err_t drv_battery_clear_callbacks(void);

/* ============================================================================
 * Calibration
 * ============================================================================ */

esp_err_t drv_battery_calibrate(float known_voltage);
esp_err_t drv_battery_save_calibration(void);
esp_err_t drv_battery_load_calibration(void);

/* ============================================================================
 * Charging Detection
 * ============================================================================ */

bool drv_battery_is_charging(void);
esp_err_t drv_battery_set_charging_gpio(uint8_t gpio);

/* ============================================================================
 * Power Management Integration
 * ============================================================================ */

esp_err_t drv_battery_check_sleep_conditions(void);

#ifdef __cplusplus
}
#endif

#endif // DRV_BATTERY_H