#ifndef AI_VAD_H
#define AI_VAD_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Voice Activity Detection (WebRTC VAD)
 * ============================================================================ */

typedef enum {
    VAD_MODE_QUALITY = 0,    // Least aggressive
    VAD_MODE_LOW_BITRATE = 1,
    VAD_MODE_AGGRESSIVE = 2,
    VAD_MODE_VERY_AGGRESSIVE = 3  // Most aggressive
} vad_mode_t;

typedef struct {
    bool voice_detected;
    float speech_probability;
    uint32_t consecutive_speech_frames;
    uint32_t consecutive_silence_frames;
} vad_result_t;

typedef void (*vad_state_change_cb_t)(bool voice_active, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t ai_vad_init(vad_mode_t mode, uint32_t sample_rate);
esp_err_t ai_vad_deinit(void);

/* ============================================================================
 * Processing
 * ============================================================================ */

/* Process audio frame (must be 10, 20, or 30ms at 16kHz) */
esp_err_t ai_vad_process(const int16_t* audio, size_t samples, vad_result_t* result);

/* Process with state change callback */
esp_err_t ai_vad_process_with_callback(const int16_t* audio, size_t samples,
                                        vad_state_change_cb_t callback, void* user_ctx);

/* ============================================================================
 * Configuration
 * ============================================================================ */

esp_err_t ai_vad_set_mode(vad_mode_t mode);
vad_mode_t ai_vad_get_mode(void);

/* ============================================================================
 * State Management
 * ============================================================================ */

esp_err_t ai_vad_reset(void);
bool ai_vad_is_speech_active(void);
uint32_t ai_vad_get_speech_frame_count(void);
uint32_t ai_vad_get_silence_frame_count(void);

/* ============================================================================
 * Utility
 * ============================================================================ */

static inline uint32_t ai_vad_get_frame_samples(uint32_t sample_rate, uint32_t frame_ms)
{
    return (sample_rate * frame_ms) / 1000;
}

static inline bool ai_vad_is_valid_frame_size(uint32_t samples)
{
    // WebRTC VAD requires 10, 20, or 30ms frames at 8/16/32/48kHz
    return (samples == 160 || samples == 320 || samples == 480);  // 10/20/30ms at 16kHz
}

#ifdef __cplusplus
}
#endif

#endif // AI_VAD_H