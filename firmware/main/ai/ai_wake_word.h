#ifndef AI_WAKE_WORD_H
#define AI_WAKE_WORD_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Wake Word Detection (TFLite Micro)
 * ============================================================================ */

typedef void (*wake_word_cb_t)(float confidence, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t ai_wake_word_init(const char* model_path);
esp_err_t ai_wake_word_deinit(void);

/* ============================================================================
 * Processing
 * ============================================================================ */

/* Feed audio samples (16kHz, 16-bit mono) */
esp_err_t ai_wake_word_process(const int16_t* audio, size_t samples);

/* Process with callback on detection */
esp_err_t ai_wake_word_process_with_callback(const int16_t* audio, size_t samples,
                                              wake_word_cb_t callback, void* user_ctx);

/* ============================================================================
 * Configuration
 * ============================================================================ */

esp_err_t ai_wake_word_set_threshold(float threshold);  // 0.0 - 1.0
float ai_wake_word_get_threshold(void);

esp_err_t ai_wake_word_set_sensitivity(int sensitivity);  // 0-10
int ai_wake_word_get_sensitivity(void);

/* ============================================================================
 * Status
 * ============================================================================ */

bool ai_wake_word_is_initialized(void);
const char* ai_wake_word_get_model_info(void);

/* ============================================================================
 * Training Helper (for Edge Impulse export)
 * ============================================================================ */

typedef struct {
    const char* model_name;
    uint32_t sample_rate;
    uint32_t window_size_ms;
    uint32_t num_mfcc_features;
    uint32_t num_classes;
    const char** class_labels;
} wake_word_model_info_t;

esp_err_t ai_wake_word_get_model_info(wake_word_model_info_t* info);

#ifdef __cplusplus
}
#endif

#endif // AI_WAKE_WORD_H