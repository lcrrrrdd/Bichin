#ifndef BEHAVIOR_EXPRESSIONS_H
#define BEHAVIOR_EXPRESSIONS_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_types.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Eye Expressions & Animations for SSD1306
 * ============================================================================ */

typedef struct {
    int16_t left_eye_x, left_eye_y;
    int16_t right_eye_x, right_eye_y;
    uint16_t eye_width, eye_height;
    uint16_t pupil_width, pupil_height;
    int16_t pupil_offset_x, pupil_offset_y;
    uint8_t eyelid_progress;      // 0=open, 255=closed
    bool left_blink, right_blink;
    uint32_t last_blink_ms;
    uint32_t next_blink_ms;
} eye_state_t;

typedef struct {
    pet_emotion_t emotion;
    uint8_t intensity;            // 0-255
    uint32_t start_time_ms;
    uint32_t duration_ms;
    bool active;
    bool loop;
} expression_state_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t behavior_expressions_init(void);
esp_err_t behavior_expressions_deinit(void);

/* ============================================================================
 * Main Update (call from display task)
 * ============================================================================ */

esp_err_t behavior_expressions_update(uint32_t delta_ms);
esp_err_t behavior_expressions_render(void);

/* ============================================================================
 * Expression Control
 * ============================================================================ */

esp_err_t behavior_expressions_set_emotion(pet_emotion_t emotion, uint8_t intensity, uint32_t duration_ms);
esp_err_t behavior_expressions_set_eye_pattern(pet_eye_pattern_t pattern);
esp_err_t behavior_expressions_look_at(int16_t x, int16_t y);  // -100 to +100
esp_err_t behavior_expressions_blink(bool force);
esp_err_t behavior_expressions_wink(bool left_eye);

/* ============================================================================
 * Predefined Expressions
 * ============================================================================ */

esp_err_t behavior_expressions_neutral(void);
esp_err_t behavior_expressions_happy(uint8_t intensity);
esp_err_t behavior_expressions_sad(uint8_t intensity);
esp_err_t behavior_expressions_angry(uint8_t intensity);
esp_err_t behavior_expressions_surprised(uint8_t intensity);
esp_err_t behavior_expressions_sleepy(uint8_t intensity);
esp_err_t behavior_expressions_curious(uint8_t intensity);
esp_err_t behavior_expressions_confused(uint8_t intensity);
esp_err_t behavior_expressions_loving(uint8_t intensity);
esp_err_t behavior_expressions_sleep(void);
esp_err_t behavior_expressions_wake(void);
esp_err_t behavior_expressions_thinking(uint32_t anim_frame);
esp_err_t behavior_expressions_listening(uint32_t anim_frame);

/* ============================================================================
 * Eye Animation Parameters
 * ============================================================================ */

esp_err_t behavior_expressions_set_eye_shape(uint16_t width, uint16_t height);
esp_err_t behavior_expressions_set_pupil_size(uint16_t width, uint16_t height);
esp_err_t behavior_expressions_set_eye_position(int16_t left_x, int16_t left_y, int16_t right_x, int16_t right_y);
esp_err_t behavior_expressions_set_blink_rate(uint32_t min_ms, uint32_t max_ms);

/* ============================================================================
 * Status
 * ============================================================================ */

pet_emotion_t behavior_expressions_get_current_emotion(void);
uint8_t behavior_expressions_get_intensity(void);
bool behavior_expressions_is_animating(void);
uint32_t behavior_expressions_get_remaining_ms(void);

/* ============================================================================
 * Low-level Drawing (called by render)
 * ============================================================================ */

void behavior_expressions_draw_eye(int16_t cx, int16_t cy, bool is_left);
void behavior_expressions_draw_pupil(int16_t cx, int16_t cy, int16_t offset_x, int16_t offset_y, bool is_left);
void behavior_expressions_draw_eyelid(int16_t cx, int16_t cy, uint8_t progress, bool is_left);

#ifdef __cplusplus
}
#endif

#endif // BEHAVIOR_EXPRESSIONS_H