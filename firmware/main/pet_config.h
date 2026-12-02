#ifndef PET_CONFIG_H
#define PET_CONFIG_H

/* ============================================================================
 * Desktop Pet Robot - Hardware Configuration
 * ESP32-S3 DevKitC-1 N16R8 Pinout
 * ============================================================================ */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * I2C Bus Configuration
 * ============================================================================ */
#define PET_I2C_PORT              I2C_NUM_0
#define PET_I2C_SDA_GPIO          21
#define PET_I2C_SCL_GPIO          22
#define PET_I2C_FREQ_HZ           400000
#define PET_I2C_TIMEOUT_MS        1000

/* ============================================================================
 * SSD1306 Display (I2C)
 * ============================================================================ */
#define PET_DISPLAY_I2C_ADDR      0x3C
#define PET_DISPLAY_WIDTH         128
#define PET_DISPLAY_HEIGHT        64
#define PET_DISPLAY_RESET_GPIO    GPIO_NUM_NC  // No hardware reset
#define PET_DISPLAY_CONTRAST      0xCF

/* ============================================================================
 * MPR121 Capacitive Touch (I2C)
 * ============================================================================ */
#define PET_TOUCH_I2C_ADDR        0x5A
#define PET_TOUCH_INT_GPIO        4
#define PET_TOUCH_NUM_ELECTRODES  12
#define PET_TOUCH_THRESHOLD_TOUCH  12
#define PET_TOUCH_THRESHOLD_RELEASE 6
#define PET_TOUCH_DEBOUNCE_MS     50

/* Electrode mapping (customize based on physical layout) */
#define PET_TOUCH_ELECTRODE_HEAD_TOP     0
#define PET_TOUCH_ELECTRODE_HEAD_LEFT    1
#define PET_TOUCH_ELECTRODE_HEAD_RIGHT   2
#define PET_TOUCH_ELECTRODE_HEAD_BACK    3
#define PET_TOUCH_ELECTRODE_CHIN         4
#define PET_TOUCH_ELECTRODE_CHEST        5
#define PET_TOUCH_ELECTRODE_LEFT_SIDE    6
#define PET_TOUCH_ELECTRODE_RIGHT_SIDE   7
#define PET_TOUCH_ELECTRODE_BACK         8
#define PET_TOUCH_ELECTRODE_BASE_FRONT   9
#define PET_TOUCH_ELECTRODE_BASE_LEFT    10
#define PET_TOUCH_ELECTRODE_BASE_RIGHT   11

/* ============================================================================
 * Servos (LEDC PWM)
 * ============================================================================ */
#define PET_SERVO_YAW_GPIO        13
#define PET_SERVO_PITCH_GPIO      12

#define PET_SERVO_LEDC_TIMER      LEDC_TIMER_0
#define PET_SERVO_LEDC_MODE       LEDC_LOW_SPEED_MODE
#define PET_SERVO_FREQ_HZ         50
#define PET_SERVO_RESOLUTION      LEDC_TIMER_13_BIT  // 8192 steps

#define PET_SERVO_YAW_CHANNEL     LEDC_CHANNEL_0
#define PET_SERVO_PITCH_CHANNEL   LEDC_CHANNEL_1

/* Servo pulse width limits (microseconds) - ADJUST FOR YOUR SERVOS */
#define PET_SERVO_MIN_PULSE_US    500   // 0 degrees
#define PET_SERVO_MAX_PULSE_US    2500  // 180 degrees
#define PET_SERVO_CENTER_PULSE_US 1500  // 90 degrees

/* Mechanical angle limits (degrees) */
#define PET_SERVO_YAW_MIN_DEG     -90
#define PET_SERVO_YAW_MAX_DEG     90
#define PET_SERVO_YAW_CENTER_DEG  0

#define PET_SERVO_PITCH_MIN_DEG   -45
#define PET_SERVO_PITCH_MAX_DEG   45
#define PET_SERVO_PITCH_CENTER_DEG 0

/* Servo smoothing */
#define PET_SERVO_SMOOTHING_MS    20    // Minimum time between position updates
#define PET_SERVO_MAX_SPEED_DPS   180   // Degrees per second max

/* ============================================================================
 * I2S Microphone (INMP441 / ICS-43434) - I2S_NUM_0
 * ============================================================================ */
#define PET_I2S_MIC_PORT          I2S_NUM_0
#define PET_I2S_MIC_SAMPLE_RATE   16000
#define PET_I2S_MIC_BITS_PER_SAMPLE 16
#define PET_I2S_MIC_CHANNEL_FMT   I2S_CHANNEL_FMT_ONLY_LEFT
#define PET_I2S_MIC_COMM_FMT      I2S_COMM_FMT_STAND_I2S
#define PET_I2S_MIC_DMA_BUF_COUNT 4
#define PET_I2S_MIC_DMA_BUF_LEN   512  // Samples per buffer

#define PET_I2S_MIC_BCLK_GPIO     33  // SCK
#define PET_I2S_MIC_WS_GPIO       25  // WS (LRCLK) - SHARED with AMP
#define PET_I2S_MIC_DIN_GPIO      32  // SD (Data In)
#define PET_I2S_MIC_DOUT_GPIO     GPIO_NUM_NC

/* INMP441 specific: L/R pin to GND = Left channel */
/* WS: LOW = Left, HIGH = Right */

/* ============================================================================
 * I2S Amplifier (MAX98357A) - I2S_NUM_1
 * ============================================================================ */
#define PET_I2S_AMP_PORT          I2S_NUM_1
#define PET_I2S_AMP_SAMPLE_RATE   16000
#define PET_I2S_AMP_BITS_PER_SAMPLE 16
#define PET_I2S_AMP_CHANNEL_FMT   I2S_CHANNEL_FMT_RIGHT_LEFT  // Mono -> both channels
#define PET_I2S_AMP_COMM_FMT      I2S_COMM_FMT_STAND_I2S
#define PET_I2S_AMP_DMA_BUF_COUNT 4
#define PET_I2S_AMP_DMA_BUF_LEN   512

#define PET_I2S_AMP_BCLK_GPIO     26  // BCLK
#define PET_I2S_AMP_WS_GPIO       27  // LRCLK
#define PET_I2S_AMP_DIN_GPIO      25  // DIN (SHARED with MIC WS!)
#define PET_I2S_AMP_DOUT_GPIO     GPIO_NUM_NC
#define PET_I2S_AMP_SD_GPIO       GPIO_NUM_NC

/* MAX98357A: SD_MODE pin to GND = I2S mode */
/* GAIN pin: GND=12dB, Float=9dB, VDD=6dB */

/* ============================================================================
 * SD Card (SPI - HSPI)
 * ============================================================================ */
#define PET_SD_SPI_HOST           SPI2_HOST
#define PET_SD_SPI_DMA_CHAN       SPI_DMA_CH_AUTO

#define PET_SD_CS_GPIO            5
#define PET_SD_SCLK_GPIO          18
#define PET_SD_MISO_GPIO          19
#define PET_SD_MOSI_GPIO          23

#define PET_SD_FREQ_HZ            20000000  // 20MHz
#define PET_SD_MOUNT_POINT        "/sdcard"
#define PET_SD_MAX_FILES          4
#define PET_SD_FORMAT_IF_MOUNT_FAILED true

/* ============================================================================
 * Battery Monitoring (ADC)
 * ============================================================================ */
#define PET_BATTERY_ADC_UNIT      ADC_UNIT_1
#define PET_BATTERY_ADC_CHANNEL   ADC_CHANNEL_0  // GPIO1
#define PET_BATTERY_ADC_ATTEN     ADC_ATTEN_DB_12
#define PET_BATTERY_DIVIDER_R1    100000.0f  // 100k upper
#define PET_BATTERY_DIVIDER_R2    100000.0f  // 100k lower
#define PET_BATTERY_DIVIDER_RATIO ((PET_BATTERY_DIVIDER_R1 + PET_BATTERY_DIVIDER_R2) / PET_BATTERY_DIVIDER_R2)

#define PET_BATTERY_MIN_VOLTAGE   3.0f   // Empty
#define PET_BATTERY_MAX_VOLTAGE   4.2f   // Full
#define PET_BATTERY_LOW_VOLTAGE   3.3f   // Low warning
#define PET_BATTERY_CRITICAL_VOLTAGE 3.0f // Critical - shutdown

#define PET_BATTERY_SAMPLE_COUNT  32
#define PET_BATTERY_CHECK_INTERVAL_MS 30000

/* ============================================================================
 * Status LED (Built-in RGB on ESP32-S3 DevKitC-1)
 * ============================================================================ */
#define PET_STATUS_LED_GPIO       38  // Built-in RGB LED
#define PET_STATUS_LED_BRIGHTNESS 20  // 0-255

/* ============================================================================
 * Camera (Future - ESP32-S3 specific pins)
 * ============================================================================ */
// #define PET_CAMERA_ENABLED        1
// #define PET_CAMERA_PIN_PWDN       -1
// #define PET_CAMERA_PIN_RESET      -1
// #define PET_CAMERA_PIN_XCLK       10
// #define PET_CAMERA_PIN_SIOD       21  // Shared with I2C
// #define PET_CAMERA_PIN_SIOC       22  // Shared with I2C
// #define PET_CAMERA_PIN_D7         9
// #define PET_CAMERA_PIN_D6         8
// #define PET_CAMERA_PIN_D5         7
// #define PET_CAMERA_PIN_D4         6
// #define PET_CAMERA_PIN_D3         5
// #define PET_CAMERA_PIN_D2         4
// #define PET_CAMERA_PIN_D1         3
// #define PET_CAMERA_PIN_D0         2
// #define PET_CAMERA_PIN_VSYNC      1
// #define PET_CAMERA_PIN_HREF       0
// #define PET_CAMERA_PIN_PCLK       11

/* ============================================================================
 * Button (Boot button on DevKitC-1)
 * ============================================================================ */
#define PET_BOOT_BUTTON_GPIO      0

/* ============================================================================
 * AI Model Paths (on SD Card LittleFS)
 * ============================================================================ */
#define PET_MODEL_WAKE_WORD       "/sdcard/models/wake_word.tflite"
#define PET_MODEL_WHISPER         "/sdcard/models/whisper_tiny.bin"
#define PET_MODEL_LLM             "/sdcard/models/gemma_2b_q4.bin"
#define PET_MODEL_TTS             "/sdcard/models/piper_pt_br.onnx"
#define PET_MODEL_FACE_DETECT     "/sdcard/models/face_detect.bin"

/* ============================================================================
 * Audio Processing
 * ============================================================================ */
#define PET_VAD_FRAME_MS          30
#define PET_VAD_AGGRESSIVENESS    2  // 0-3 (WebRTC VAD)
#define PET_WAKE_WORD_THRESHOLD   0.7f  // 0.0-1.0
#define PET_AUDIO_GAIN            1.0f
#define PET_AUDIO_HIGH_PASS_HZ    80

/* ============================================================================
 * Behavior Timing
 * ============================================================================ */
#define PET_IDLE_TIMEOUT_MS       30000      // 30s no interaction -> sleep
#define PET_LISTENING_TIMEOUT_MS  10000      // 10s listening -> back to idle
#define PET_PROCESSING_TIMEOUT_MS 30000      // 30s max AI processing
#define PET_TRACKING_TIMEOUT_MS   5000       // 5s no target -> stop tracking
#define PET_BLINK_INTERVAL_MIN_MS 3000
#define PET_BLINK_INTERVAL_MAX_MS 8000
#define PET_EXPRESSION_HOLD_MS    2000

/* ============================================================================
 * Power Management
 * ============================================================================ */
#define PET_DEEP_SLEEP_ENABLED    1
#define PET_WAKEUP_TOUCH_ENABLED  1
#define PET_WAKEUP_TIMER_ENABLED  1
#define PET_WAKEUP_GPIO_ENABLED   1
#define PET_SLEEP_MIN_BATTERY_PCT 10

/* ============================================================================
 * Debug / Logging
 * ============================================================================ */
#define PET_LOG_LEVEL             ESP_LOG_INFO
#define PET_LOG_TAG               "PET_ROBOT"
#define PET_ENABLE_PROFILING      0

/* ============================================================================
 * Version Info
 * ============================================================================ */
#define PET_HW_VERSION            "1.0"
#define PET_FW_VERSION            "0.1.0"
#define PET_BUILD_DATE            __DATE__
#define PET_BUILD_TIME            __TIME__

#ifdef __cplusplus
}
#endif

#endif // PET_CONFIG_H