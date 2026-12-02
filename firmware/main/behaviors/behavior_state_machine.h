#ifndef BEHAVIOR_STATE_MACHINE_H
#define BEHAVIOR_STATE_MACHINE_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_types.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Pet State Machine
 * Manages high-level behavior states and transitions
 * ============================================================================ */

typedef struct {
    pet_state_t current_state;
    pet_state_t previous_state;
    uint32_t state_enter_time_ms;
    uint32_t state_timeout_ms;
    
    // Triggers
    bool voice_detected;
    bool wake_word_detected;
    bool face_detected;
    bool touch_active;
    pet_touch_event_t last_touch_event;
    bool stt_ready;
    bool llm_ready;
    bool tts_ready;
    bool audio_playing;
    bool servo_moving;
    bool battery_low;
    bool battery_critical;
    bool shutdown_requested;
    
    // Behavior params
    int16_t look_target_x;    // -100 to +100
    int16_t look_target_y;    // -100 to +100
    pet_emotion_t current_emotion;
    uint8_t emotion_intensity;
    pet_eye_pattern_t eye_pattern;
} pet_state_machine_ctx_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t behavior_sm_init(void);
esp_err_t behavior_sm_deinit(void);

/* ============================================================================
 * State Management
 * ============================================================================ */

esp_err_t behavior_sm_update(void);  // Call periodically from main loop or task
esp_err_t behavior_sm_set_state(pet_state_t new_state);
pet_state_t behavior_sm_get_state(void);
pet_state_t behavior_sm_get_previous_state(void);
uint32_t behavior_sm_get_state_duration_ms(void);

/* ============================================================================
 * Event Handlers (called from other tasks via queue/events)
 * ============================================================================ */

esp_err_t behavior_sm_on_voice_detected(bool detected);
esp_err_t behavior_sm_on_wake_word(float confidence);
esp_err_t behavior_sm_on_touch_event(const pet_touch_data_t* touch);
esp_err_t behavior_sm_on_face_detected(bool detected, int16_t x, int16_t y);
esp_err_t behavior_sm_on_stt_result(const char* text);
esp_err_t behavior_sm_on_llm_response(const char* response);
esp_err_t behavior_sm_on_tts_ready(void);
esp_err_t behavior_sm_on_tts_complete(void);
esp_err_t behavior_sm_on_servo_idle(void);
esp_err_t behavior_sm_on_battery_low(void);
esp_err_t behavior_sm_on_battery_critical(void);
esp_err_t behavior_sm_on_shutdown(void);

/* ============================================================================
 * Behavior Actions
 * ============================================================================ */

esp_err_t behavior_sm_start_listening(void);
esp_err_t behavior_sm_start_tracking(int16_t x, int16_t y);
esp_err_t behavior_sm_start_processing(void);
esp_err_t behavior_sm_start_speaking(const char* text);
esp_err_t behavior_sm_start_action(pet_emotion_t emotion, uint8_t intensity);
esp_err_t behavior_sm_go_idle(void);
esp_err_t behavior_sm_go_sleep(void);

/* ============================================================================
 * Idle Behaviors
 * ============================================================================ */

esp_err_t behavior_sm_set_idle_behavior(uint8_t behavior_id);
uint8_t behavior_sm_get_idle_behavior(void);

/* ============================================================================
 * Context Access
 * ============================================================================ */

const pet_state_machine_ctx_t* behavior_sm_get_context(void);

/* ============================================================================
 * Debug
 * ============================================================================ */

void behavior_sm_print_state(void);
const char* behavior_sm_state_to_str(pet_state_t state);

#ifdef __cplusplus
}
#endif

#endif // BEHAVIOR_STATE_MACHINE_H