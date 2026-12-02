#ifndef DRV_I2S_MIC_H
#define DRV_I2S_MIC_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * I2S Microphone Driver (INMP441 / ICS-43434)
 * ============================================================================ */

typedef struct {
    uint32_t sample_rate;
    uint32_t bits_per_sample;
    uint32_t channels;
    uint32_t dma_buf_count;
    uint32_t dma_buf_len;
} i2s_mic_config_t;

typedef void (*i2s_mic_data_cb_t)(const int16_t* data, size_t samples, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_i2s_mic_init(const i2s_mic_config_t* config);
esp_err_t drv_i2s_mic_deinit(void);

/* ============================================================================
 * Control
 * ============================================================================ */

esp_err_t drv_i2s_mic_start(void);
esp_err_t drv_i2s_mic_stop(void);

/* ============================================================================
 * Data Reading (polling mode)
 * ============================================================================ */

esp_err_t drv_i2s_mic_read(int16_t* buffer, size_t max_samples, size_t* samples_read, TickType_t timeout);

/* ============================================================================
 * Callback Mode (for VAD/wake word)
 * ============================================================================ */

esp_err_t drv_i2s_mic_set_callback(i2s_mic_data_cb_t callback, void* user_ctx);
esp_err_t drv_i2s_mic_clear_callback(void);

/* ============================================================================
 * Gain Control
 * ============================================================================ */

esp_err_t drv_i2s_mic_set_gain(float gain);
float drv_i2s_mic_get_gain(void);

/* ============================================================================
 * Status
 * ============================================================================ */

bool drv_i2s_mic_is_running(void);
uint32_t drv_i2s_mic_get_sample_rate(void);

/* ============================================================================
 * VAD Helper (simple RMS-based)
 * ============================================================================ */

typedef struct {
    float rms;
    float peak;
    bool voice_detected;
    uint32_t silent_frames;
    uint32_t voice_frames;
} i2s_mic_vad_result_t;

i2s_mic_vad_result_t drv_i2s_mic_compute_vad(const int16_t* data, size_t samples,
                                              float threshold, uint32_t* silent_frame_count);

#ifdef __cplusplus
}
#endif

#endif // DRV_I2S_MIC_H