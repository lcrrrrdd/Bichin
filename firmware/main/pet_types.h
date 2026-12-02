#ifndef PET_TYPES_H
#define PET_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Constants
 * ============================================================================ */

#define PET_FIRMWARE_VERSION      "0.1.0"
#define PET_DEVICE_NAME           "DesktopPet"
#define PET_BLE_NAME              "DesktopPet-%04X"

#define PET_AUDIO_SAMPLE_RATE     16000
#define PET_AUDIO_FRAME_MS        20
#define PET_AUDIO_FRAME_SAMPLES   (PET_AUDIO_SAMPLE_RATE * PET_AUDIO_FRAME_MS / 1000)  // 320
#define PET_AUDIO_FRAME_BYTES     (PET_AUDIO_FRAME_SAMPLES * 2)  // 16-bit PCM

#define PET_I2S_MIC_NUM           I2S_NUM_0
#define PET_I2S_AMP_NUM           I2S_NUM_1

#define PET_SERVO_YAW_CHANNEL     LEDC_CHANNEL_0
#define PET_SERVO_PITCH_CHANNEL   LEDC_CHANNEL_1
#define PET_SERVO_TIMER           LEDC_TIMER_0
#define PET_SERVO_FREQ_HZ         50
#define PET_SERVO_RESOLUTION      LEDC_TIMER_13_BIT

#define PET_DISPLAY_WIDTH         128
#define PET_DISPLAY_HEIGHT        64
#define PET_DISPLAY_I2C_ADDR      0x3C

#define PET_TOUCH_I2C_ADDR        0x5A  // MPR121 default
#define PET_TOUCH_NUM_CHANNELS    12

#define PET_SD_SPI_HOST           SPI2_HOST
#define PET_SD_MOUNT_POINT        "/sdcard"
#define PET_SD_MAX_FILES          4

#define PET_BATTERY_ADC_CHANNEL   ADC_CHANNEL_0  // GPIO1
#define PET_BATTERY_DIVIDER_RATIO 2.0f  // 100k/100k divider

#define PET_QUEUE_SIZE            16
#define PET_RINGBUF_SIZE          (32 * 1024)  // 32KB audio ring buffer

#define PET_TASK_STACK_AUDIO      8192
#define PET_TASK_STACK_SERVOS     4096
#define PET_TASK_STACK_DISPLAY    4096
#define PET_TASK_STACK_TOUCH      3072
#define PET_TASK_STACK_AI         16384
#define PET_TASK_STACK_SD         4096
#define PET_TASK_STACK_POWER      3072

/* ============================================================================
 * Enums
 * ============================================================================ */

typedef enum {
    PET_STATE_SLEEPING   = 0,  // Deep sleep, waiting for wake
    PET_STATE_WAKING     = 1,  // Transitioning from sleep
    PET_STATE_IDLE       = 2,  // Awake, idle animations
    PET_STATE_LISTENING  = 3,  // Voice activity detected
    PET_STATE_TRACKING   = 4,  // Following face/sound
    PET_STATE_PROCESSING = 5,  // AI inference (STT/LLM/TTS)
    PET_STATE_SPEAKING   = 6,  // Playing TTS audio
    PET_STATE_ACTION     = 7,  // Moving servos, expressions
    PET_STATE_ERROR      = 8,  // Error state
    PET_STATE_MAX
} pet_state_t;

typedef enum {
    PET_CMD_NONE          = 0,
    PET_CMD_LOOK_AT       = 1,  // params: x, y (0-100%)
    PET_CMD_MOVE_SERVO    = 2,  // params: servo_id, angle
    PET_CMD_PLAY_SOUND    = 3,  // params: sound_id
    PET_CMD_SPEAK         = 4,  // params: text pointer (queued separately)
    PET_CMD_SHOW_EMOTION  = 5,  // params: emotion_id, intensity
    PET_CMD_SET_EYE_PATTERN = 6, // params: pattern_id
    PET_CMD_SLEEP         = 7,  // Enter deep sleep
    PET_CMD_WAKE          = 8,  // Wake from sleep
    PET_CMD_SET_VOLUME    = 9,  // params: volume (0-100)
    PET_CMD_CALIBRATE     = 10, // Calibrate servos/touch
    PET_CMD_MAX
} pet_command_type_t;

typedef enum {
    PET_EMOTION_NEUTRAL   = 0,
    PET_EMOTION_HAPPY     = 1,
    PET_EMOTION_SAD       = 2,
    PET_EMOTION_ANGRY     = 3,
    PET_EMOTION_SURPRISED = 4,
    PET_EMOTION_SLEEPY    = 5,
    PET_EMOTION_CURIOUS   = 6,
    PET_EMOTION_CONFUSED  = 7,
    PET_EMOTION_LOVING    = 8,
    PET_EMOTION_MAX
} pet_emotion_t;

typedef enum {
    PET_EYE_PATTERN_BLINK      = 0,
    PET_EYE_PATTERN_LOOK_LEFT  = 1,
    PET_EYE_PATTERN_LOOK_RIGHT = 2,
    PET_EYE_PATTERN_LOOK_UP    = 3,
    PET_EYE_PATTERN_LOOK_DOWN  = 4,
    PET_EYE_PATTERN_WIDE       = 5,
    PET_EYE_PATTERN_NARROW     = 6,
    PET_EYE_PATTERN_HEART      = 7,
    PET_EYE_PATTERN_SLEEP      = 8,
    PET_EYE_PATTERN_SCAN       = 9,
    PET_EYE_PATTERN_MAX
} pet_eye_pattern_t;

typedef enum {
    PET_TOUCH_EVENT_NONE   = 0,
    PET_TOUCH_EVENT_TAP    = 1,
    PET_TOUCH_EVENT_DOUBLE_TAP = 2,
    PET_TOUCH_EVENT_HOLD   = 3,
    PET_TOUCH_EVENT_SWIPE_L = 4,
    PET_TOUCH_EVENT_SWIPE_R = 5,
    PET_TOUCH_EVENT_SWIPE_U = 6,
    PET_TOUCH_EVENT_SWIPE_D = 7,
    PET_TOUCH_EVENT_MAX
} pet_touch_event_t;

typedef enum {
    PET_SERVO_YAW   = 0,  // Base rotation (left/right)
    PET_SERVO_PITCH = 1,  // Neck up/down
    PET_SERVO_MAX
} pet_servo_id_t;

typedef enum {
    PET_SOUND_STARTUP    = 0,
    PET_SOUND_SHUTDOWN   = 1,
    PET_SOUND_WAKE       = 2,
    PET_SOUND_SLEEP      = 3,
    PET_SOUND_HAPPY      = 4,
    PET_SOUND_SAD        = 5,
    PET_SOUND_CURIOUS    = 6,
    PET_SOUND_CONFIRM    = 7,
    PET_SOUND_ERROR      = 8,
    PET_SOUND_NOTIFICATION = 9,
    PET_SOUND_MAX
} pet_sound_id_t;

/* ============================================================================
 * Structs
 * ============================================================================ */

typedef struct {
    pet_command_type_t type;
    union {
        struct { uint8_t x; uint8_t y; } look_at;
        struct { pet_servo_id_t servo; int16_t angle; } move_servo;
        struct { pet_sound_id_t sound_id; } play_sound;
        struct { const char* text; } speak;
        struct { pet_emotion_t emotion; uint8_t intensity; } show_emotion;
        struct { pet_eye_pattern_t pattern; } set_eye_pattern;
        struct { uint8_t volume; } set_volume;
    } params;
    uint32_t timestamp_ms;
} pet_command_t;

typedef struct {
    pet_touch_event_t event;
    uint8_t channel;
    uint16_t value;
    uint32_t timestamp_ms;
} pet_touch_data_t;

typedef struct {
    int16_t yaw_angle;    // -90 to +90 degrees * 10 (0.1 deg precision)
    int16_t pitch_angle;  // -90 to +90 degrees * 10
    bool moving;
    uint32_t move_start_ms;
    uint32_t move_duration_ms;
} pet_servo_state_t;

typedef struct {
    float voltage;
    float percentage;
    bool charging;
    bool low_battery;
    bool critical_battery;
} pet_battery_state_t;

typedef struct {
    pet_state_t current_state;
    pet_state_t previous_state;
    uint32_t state_enter_time_ms;
    uint32_t idle_timeout_ms;
    bool voice_detected;
    bool face_detected;
    bool touch_active;
} pet_state_machine_t;

typedef struct {
    char name[32];
    uint8_t happiness;      // 0-100
    uint8_t energy;         // 0-100
    uint8_t curiosity;      // 0-100
    uint8_t sociability;    // 0-100
    int8_t mood;            // -100 to +100
} pet_personality_t;

typedef struct {
    int16_t* buffer;
    size_t samples;
    uint32_t timestamp_ms;
    bool vad_active;
    float rms_level;
} pet_audio_frame_t;

/* ============================================================================
 * Global Handles (extern)
 * ============================================================================ */

extern QueueHandle_t pet_cmd_queue;
extern QueueHandle_t pet_touch_queue;
extern QueueHandle_t pet_audio_playback_queue;
extern RingbufHandle_t pet_audio_capture_ringbuf;
extern EventGroupHandle_t pet_state_events;
extern TaskHandle_t pet_audio_capture_task_handle;
extern TaskHandle_t pet_audio_playback_task_handle;
extern TaskHandle_t pet_servo_task_handle;
extern TaskHandle_t pet_display_task_handle;
extern TaskHandle_t pet_touch_task_handle;
extern TaskHandle_t pet_ai_inference_task_handle;
extern TaskHandle_t pet_sd_logger_task_handle;
extern TaskHandle_t pet_power_mgmt_task_handle;

/* ============================================================================
 * Event Bits
 * ============================================================================ */

#define PET_EVENT_BIT_VOICE_DETECTED    (1 << 0)
#define PET_EVENT_BIT_WAKE_WORD         (1 << 1)
#define PET_EVENT_BIT_TOUCH_EVENT       (1 << 2)
#define PET_EVENT_BIT_FACE_DETECTED     (1 << 3)
#define PET_EVENT_BIT_STT_READY         (1 << 4)
#define PET_EVENT_BIT_LLM_READY         (1 << 5)
#define PET_EVENT_BIT_TTS_READY         (1 << 6)
#define PET_EVENT_BIT_AUDIO_PLAYING     (1 << 7)
#define PET_EVENT_BIT_SERVO_MOVING      (1 << 8)
#define PET_EVENT_BIT_BATTERY_LOW       (1 << 9)
#define PET_EVENT_BIT_BATTERY_CRITICAL  (1 << 10)
#define PET_EVENT_BIT_SD_READY          (1 << 11)
#define PET_EVENT_BIT_WIFI_CONNECTED    (1 << 12)
#define PET_EVENT_BIT_OTA_UPDATE        (1 << 13)
#define PET_EVENT_BIT_ERROR             (1 << 14)
#define PET_EVENT_BIT_SHUTDOWN          (1 << 15)

/* ============================================================================
 * Helper Macros
 * ============================================================================ */

#define PET_MIN(a, b) ((a) < (b) ? (a) : (b))
#define PET_MAX(a, b) ((a) > (b) ? (a) : (b))
#define PET_CLAMP(val, min, max) PET_MAX(PET_MIN(val, max), min)

#define PET_DEG_TO_SERVO_US(deg)  (500 + ((deg) + 90) * 2000 / 180)  // 500-2500us for -90 to +90

#define PET_MS_TO_TICKS(ms)       pdMS_TO_TICKS(ms)

/* ============================================================================
 * Function Prototypes (Core)
 * ============================================================================ */

esp_err_t pet_system_init(void);
esp_err_t pet_system_start(void);
esp_err_t pet_system_shutdown(void);

void pet_send_command(const pet_command_t* cmd);
void pet_send_command_from_isr(const pet_command_t* cmd, BaseType_t* pxHigherPriorityTaskWoken);

pet_state_t pet_get_state(void);
void pet_set_state(pet_state_t new_state);

const char* pet_state_to_str(pet_state_t state);
const char* pet_emotion_to_str(pet_emotion_t emotion);
const char* pet_command_to_str(pet_command_type_t cmd);

#ifdef __cplusplus
}
#endif

#endif // PET_TYPES_H