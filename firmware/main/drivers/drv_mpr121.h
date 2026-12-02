#ifndef DRV_MPR121_H
#define DRV_MPR121_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"
#include "pet_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * MPR121 Capacitive Touch Driver (12 channels via I2C)
 * ============================================================================ */

typedef struct {
    uint8_t touch_threshold[PET_TOUCH_NUM_ELECTRODES];
    uint8_t release_threshold[PET_TOUCH_NUM_ELECTRODES];
    uint8_t debounce_touch;
    uint8_t debounce_release;
    uint16_t filter_config;  // MPR121 filter settings
} mpr121_config_t;

typedef void (*mpr121_event_cb_t)(uint8_t electrode, pet_touch_event_t event, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_mpr121_init(const mpr121_config_t* config);
esp_err_t drv_mpr121_deinit(void);

/* ============================================================================
 * Configuration
 * ============================================================================ */

esp_err_t drv_mpr121_set_thresholds(uint8_t electrode, uint8_t touch_thresh, uint8_t release_thresh);
esp_err_t drv_mpr121_get_thresholds(uint8_t electrode, uint8_t* touch_thresh, uint8_t* release_thresh);
esp_err_t drv_mpr121_set_debounce(uint8_t touch_debounce, uint8_t release_debounce);
esp_err_t drv_mpr121_set_filter_config(uint16_t config);

/* ============================================================================
 * Reading
 * ============================================================================ */

esp_err_t drv_mpr121_read_touched(uint16_t* touched_mask);
esp_err_t drv_mpr121_read_filtered(uint8_t electrode, uint16_t* value);
esp_err_t drv_mpr121_read_baseline(uint8_t electrode, uint16_t* value);
esp_err_t drv_mpr121_read_all_filtered(uint16_t* values);
esp_err_t drv_mpr121_read_all_baselines(uint16_t* values);

/* ============================================================================
 * Event Callback
 * ============================================================================ */

esp_err_t drv_mpr121_set_event_callback(mpr121_event_cb_t callback, void* user_ctx);
esp_err_t drv_mpr121_clear_event_callback(void);

/* ============================================================================ 
 * Interrupt Handling
 * ============================================================================ */

esp_err_t drv_mpr121_enable_interrupt(bool enable);
void drv_mpr121_isr_handler(void* arg);  // Call from GPIO ISR

/* ============================================================================
 * Calibration / Auto-config
 * ============================================================================ */

esp_err_t drv_mpr121_auto_calibrate(void);
esp_err_t drv_mpr121_save_calibration(void);
esp_err_t drv_mpr121_load_calibration(void);

/* ============================================================================
 * Status
 * ============================================================================ */

bool drv_mpr121_is_touched(uint8_t electrode);
uint16_t drv_mpr121_get_filtered_data(uint8_t electrode);
uint16_t drv_mpr121_get_baseline_data(uint8_t electrode);

#ifdef __cplusplus
}
#endif

#endif // DRV_MPR121_H