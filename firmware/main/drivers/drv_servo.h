#ifndef DRV_SERVO_H
#define DRV_SERVO_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"
#include "pet_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Servo Driver for Desktop Pet Robot
 * Uses LEDC (PWM) for smooth control
 * ============================================================================ */

typedef struct {
    int16_t current_angle;      // Current angle * 10 (0.1 deg precision)
    int16_t target_angle;       // Target angle * 10
    int16_t min_angle;          // Minimum angle * 10
    int16_t max_angle;          // Maximum angle * 10
    uint16_t min_pulse_us;      // Minimum pulse width
    uint16_t max_pulse_us;      // Maximum pulse width
    uint32_t move_start_ms;     // Movement start time
    uint32_t move_duration_ms;  // Movement duration
    bool moving;                // Currently moving
    bool attached;              // Servo attached
} servo_state_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_servo_init(void);
esp_err_t drv_servo_deinit(void);

/* ============================================================================
 * Servo Control
 * ============================================================================ */

esp_err_t drv_servo_attach(pet_servo_id_t servo);
esp_err_t drv_servo_detach(pet_servo_id_t servo);

esp_err_t drv_servo_set_angle(pet_servo_id_t servo, int16_t angle_x10);
esp_err_t drv_servo_move_to(pet_servo_id_t servo, int16_t angle_x10, uint32_t duration_ms);
esp_err_t drv_servo_move_smooth(pet_servo_id_t servo, int16_t angle_x10, uint32_t duration_ms);

/* Get current servo state */
esp_err_t drv_servo_get_state(pet_servo_id_t servo, servo_state_t* state);

/* ============================================================================
 * Calibration
 * ============================================================================ */

esp_err_t drv_servo_calibrate(pet_servo_id_t servo,
                               int16_t min_angle_x10, int16_t max_angle_x10,
                               uint16_t min_pulse_us, uint16_t max_pulse_us);

esp_err_t drv_servo_save_calibration(void);
esp_err_t drv_servo_load_calibration(void);

/* ============================================================================
 * Update Loop (call from servo task)
 * ============================================================================ */

void drv_servo_update(void);

/* ============================================================================
 * Utility
 * ============================================================================ */

static inline uint32_t drv_servo_angle_to_pulse(servo_state_t* state, int16_t angle_x10)
{
    // Map angle to pulse width
    int32_t range = state->max_angle - state->min_angle;
    if (range == 0) return state->min_pulse_us;

    int32_t pulse_range = state->max_pulse_us - state->min_pulse_us;
    int32_t angle_offset = angle_x10 - state->min_angle;

    return state->min_pulse_us + (pulse_range * angle_offset) / range;
}

static inline int16_t drv_servo_pulse_to_angle(servo_state_t* state, uint32_t pulse_us)
{
    // Map pulse width to angle
    int32_t pulse_range = state->max_pulse_us - state->min_pulse_us;
    if (pulse_range == 0) return state->min_angle;

    int32_t angle_range = state->max_angle - state->min_angle;
    int32_t pulse_offset = (int32_t)pulse_us - state->min_pulse_us;

    return state->min_angle + (angle_range * pulse_offset) / pulse_range;
}

#ifdef __cplusplus
}
#endif

#endif // DRV_SERVO_H