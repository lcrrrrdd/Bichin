/*
 * Desktop Pet Robot - Main Entry Point
 * ESP32-S3 Firmware
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"
#include "freertos/ringbuf.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_spi_flash.h"
#include "esp_ota_ops.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "esp_sleep.h"
#include "esp_pm.h"

#include "pet_types.h"
#include "pet_config.h"

/* ============================================================================
 * Global Variables
 * ============================================================================ */

static const char* TAG = PET_LOG_TAG;

QueueHandle_t pet_cmd_queue = NULL;
QueueHandle_t pet_touch_queue = NULL;
QueueHandle_t pet_audio_playback_queue = NULL;
RingbufHandle_t pet_audio_capture_ringbuf = NULL;
EventGroupHandle_t pet_state_events = NULL;

TaskHandle_t pet_audio_capture_task_handle = NULL;
TaskHandle_t pet_audio_playback_task_handle = NULL;
TaskHandle_t pet_servo_task_handle = NULL;
TaskHandle_t pet_display_task_handle = NULL;
TaskHandle_t pet_touch_task_handle = NULL;
TaskHandle_t pet_ai_inference_task_handle = NULL;
TaskHandle_t pet_sd_logger_task_handle = NULL;
TaskHandle_t pet_power_mgmt_task_handle = NULL;

/* ============================================================================
 * Forward Declarations (Task Functions)
 * ============================================================================ */

void task_audio_capture(void* pvParameters);
void task_audio_playback(void* pvParameters);
void task_servos(void* pvParameters);
void task_display(void* pvParameters);
void task_touch(void* pvParameters);
void task_ai_inference(void* pvParameters);
void task_sd_logger(void* pvParameters);
void task_power_mgmt(void* pvParameters);

/* ============================================================================
 * System Initialization
 * ============================================================================ */

static esp_err_t init_nvs(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition truncated, erasing...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    return ret;
}

static esp_err_t init_queues_and_events(void)
{
    pet_cmd_queue = xQueueCreate(PET_QUEUE_SIZE, sizeof(pet_command_t));
    if (!pet_cmd_queue) {
        ESP_LOGE(TAG, "Failed to create command queue");
        return ESP_FAIL;
    }

    pet_touch_queue = xQueueCreate(PET_QUEUE_SIZE, sizeof(pet_touch_data_t));
    if (!pet_touch_queue) {
        ESP_LOGE(TAG, "Failed to create touch queue");
        return ESP_FAIL;
    }

    pet_audio_playback_queue = xQueueCreate(PET_QUEUE_SIZE, sizeof(pet_audio_frame_t*));
    if (!pet_audio_playback_queue) {
        ESP_LOGE(TAG, "Failed to create audio playback queue");
        return ESP_FAIL;
    }

    pet_audio_capture_ringbuf = xRingbufferCreate(PET_RINGBUF_SIZE, RINGBUF_TYPE_BYTEBUF);
    if (!pet_audio_capture_ringbuf) {
        ESP_LOGE(TAG, "Failed to create audio capture ring buffer");
        return ESP_FAIL;
    }

    pet_state_events = xEventGroupCreate();
    if (!pet_state_events) {
        ESP_LOGE(TAG, "Failed to create event group");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Queues and events created successfully");
    return ESP_OK;
}

static esp_err_t create_tasks(void)
{
    BaseType_t ret;

    /* Core 0: Audio capture, AI inference (heavy compute) */
    ret = xTaskCreatePinnedToCore(
        task_audio_capture,
        "audio_capture",
        PET_TASK_STACK_AUDIO,
        NULL,
        5,  // High priority
        &pet_audio_capture_task_handle,
        0   // Core 0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create audio_capture task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_audio_playback,
        "audio_playback",
        PET_TASK_STACK_AUDIO,
        NULL,
        5,  // High priority
        &pet_audio_playback_task_handle,
        0   // Core 0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create audio_playback task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_ai_inference,
        "ai_inference",
        PET_TASK_STACK_AI,
        NULL,
        5,  // High priority
        &pet_ai_inference_task_handle,
        0   // Core 0
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create ai_inference task");
        return ESP_FAIL;
    }

    /* Core 1: Servos, Display, Touch, SD, Power (I/O bound) */
    ret = xTaskCreatePinnedToCore(
        task_servos,
        "servos",
        PET_TASK_STACK_SERVOS,
        NULL,
        4,  // Medium-high priority
        &pet_servo_task_handle,
        1   // Core 1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create servos task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_display,
        "display",
        PET_TASK_STACK_DISPLAY,
        NULL,
        3,  // Medium priority
        &pet_display_task_handle,
        1   // Core 1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create display task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_touch,
        "touch",
        PET_TASK_STACK_TOUCH,
        NULL,
        2,  // Low priority
        &pet_touch_task_handle,
        1   // Core 1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create touch task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_sd_logger,
        "sd_logger",
        PET_TASK_STACK_SD,
        NULL,
        1,  // Low priority
        &pet_sd_logger_task_handle,
        1   // Core 1
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sd_logger task");
        return ESP_FAIL;
    }

    ret = xTaskCreatePinnedToCore(
        task_power_mgmt,
        "power_mgmt",
        PET_TASK_STACK_POWER,
        NULL,
        1,  // Low priority
        &pet_power_mgmt_task_handle,
        0   // Core 0 (for sleep/wake)
    );
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create power_mgmt task");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "All tasks created successfully");
    return ESP_OK;
}

static void print_system_info(void)
{
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    printf("\n");
    printf("==================================================\n");
    printf("  Desktop Pet Robot - Firmware v%s\n", PET_FW_VERSION);
    printf("  Hardware v%s\n", PET_HW_VERSION);
    printf("  Build: %s %s\n", PET_BUILD_DATE, PET_BUILD_TIME);
    printf("==================================================\n");
    printf("  Chip: %s rev %d\n", CONFIG_IDF_TARGET, chip_info.revision);
    printf("  Cores: %d\n", chip_info.cores);
    printf("  Features: %s%s%s%s\n",
           chip_info.features & CHIP_FEATURE_WIFI_BGN ? "WiFi " : "",
           chip_info.features & CHIP_FEATURE_BT ? "BT " : "",
           chip_info.features & CHIP_FEATURE_BLE ? "BLE " : "",
           chip_info.features & CHIP_FEATURE_IEEE802154 ? "802.15.4 " : "");
    printf("  Flash: %zu MB %s\n",
           spi_flash_get_chip_size() / (1024 * 1024),
           chip_info.features & CHIP_FEATURE_EMB_FLASH ? "(embedded)" : "(external)");
    printf("  Free heap: %zu bytes\n", esp_get_free_heap_size());
    printf("  Min free heap: %zu bytes\n", esp_get_minimum_free_heap_size());
    printf("  IDF Version: %s\n", esp_get_idf_version());
    printf("==================================================\n\n");
}

/* ============================================================================
 * Main Entry Point
 * ============================================================================ */

void app_main(void)
{
    esp_err_t ret;

    // Print system info
    print_system_info();

    // Initialize NVS
    ESP_LOGI(TAG, "Initializing NVS...");
    ESP_ERROR_CHECK(init_nvs());

    // Initialize queues and events
    ESP_LOGI(TAG, "Creating queues and events...");
    ESP_ERROR_CHECK(init_queues_and_events());

    // Initialize hardware drivers (implemented in driver files)
    ESP_LOGI(TAG, "Initializing hardware drivers...");
    // ESP_ERROR_CHECK(drv_ssd1306_init());
    // ESP_ERROR_CHECK(drv_servo_init());
    // ESP_ERROR_CHECK(drv_i2s_mic_init());
    // ESP_ERROR_CHECK(drv_i2s_amp_init());
    // ESP_ERROR_CHECK(drv_mpr121_init());
    // ESP_ERROR_CHECK(drv_sdcard_init());
    // ESP_ERROR_CHECK(drv_battery_init());
    // ESP_ERROR_CHECK(drv_status_led_init());

    // Create FreeRTOS tasks
    ESP_LOGI(TAG, "Creating tasks...");
    ESP_ERROR_CHECK(create_tasks());

    // Set initial state
    xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_SD_READY);
    pet_set_state(PET_STATE_WAKING);

    ESP_LOGI(TAG, "System initialization complete. Starting main loop...");

    // Main loop - monitor system health
    while (1) {
        // Check for critical errors
        EventBits_t bits = xEventGroupGetBits(pet_state_events);
        if (bits & PET_EVENT_BIT_ERROR) {
            ESP_LOGE(TAG, "Critical error detected, initiating shutdown...");
            pet_system_shutdown();
            break;
        }

        // Print heap info periodically
        static uint32_t last_heap_log = 0;
        uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (now - last_heap_log > 60000) {  // Every 60 seconds
            ESP_LOGI(TAG, "Free heap: %zu, Min free: %zu",
                     esp_get_free_heap_size(), esp_get_minimum_free_heap_size());
            last_heap_log = now;
        }

        vTaskDelay(PET_MS_TO_TICKS(1000));
    }

    // Should never reach here
    vTaskDelete(NULL);
}

/* ============================================================================
 * Public API Implementation
 * ============================================================================ */

esp_err_t pet_system_init(void)
{
    // Already done in app_main
    return ESP_OK;
}

esp_err_t pet_system_start(void)
{
    pet_set_state(PET_STATE_IDLE);
    return ESP_OK;
}

esp_err_t pet_system_shutdown(void)
{
    ESP_LOGI(TAG, "Shutting down...");

    // Send shutdown command to all tasks
    pet_command_t cmd = { .type = PET_CMD_SLEEP };
    pet_send_command(&cmd);

    // Wait for tasks to clean up
    vTaskDelay(PET_MS_TO_TICKS(1000));

    // Flush logs
    // logger_flush();

    // Enter deep sleep
    ESP_LOGI(TAG, "Entering deep sleep...");
    esp_deep_sleep_start();

    return ESP_OK;
}

void pet_send_command(const pet_command_t* cmd)
{
    if (cmd && pet_cmd_queue) {
        xQueueSend(pet_cmd_queue, cmd, PET_MS_TO_TICKS(100));
    }
}

void pet_send_command_from_isr(const pet_command_t* cmd, BaseType_t* pxHigherPriorityTaskWoken)
{
    if (cmd && pet_cmd_queue) {
        xQueueSendFromISR(pet_cmd_queue, cmd, pxHigherPriorityTaskWoken);
    }
}

pet_state_t pet_get_state(void)
{
    EventBits_t bits = xEventGroupGetBits(pet_state_events);

    if (bits & PET_EVENT_BIT_SHUTDOWN) return PET_STATE_SLEEPING;
    if (bits & PET_EVENT_BIT_ERROR) return PET_STATE_ERROR;

    // State is managed by state machine task
    // This is a simplified version
    return PET_STATE_IDLE;
}

void pet_set_state(pet_state_t new_state)
{
    static pet_state_t current_state = PET_STATE_SLEEPING;
    current_state = new_state;

    ESP_LOGI(TAG, "State changed: %s", pet_state_to_str(new_state));

    // Set corresponding event bits
    switch (new_state) {
        case PET_STATE_SLEEPING:
            xEventGroupClearBits(pet_state_events, 0xFFFF);
            xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_SHUTDOWN);
            break;
        case PET_STATE_LISTENING:
            xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_VOICE_DETECTED);
            break;
        case PET_STATE_PROCESSING:
            xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_STT_READY);
            break;
        case PET_STATE_SPEAKING:
            xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_TTS_READY | PET_EVENT_BIT_AUDIO_PLAYING);
            break;
        default:
            break;
    }
}

const char* pet_state_to_str(pet_state_t state)
{
    switch (state) {
        case PET_STATE_SLEEPING:   return "SLEEPING";
        case PET_STATE_WAKING:     return "WAKING";
        case PET_STATE_IDLE:       return "IDLE";
        case PET_STATE_LISTENING:  return "LISTENING";
        case PET_STATE_TRACKING:   return "TRACKING";
        case PET_STATE_PROCESSING: return "PROCESSING";
        case PET_STATE_SPEAKING:   return "SPEAKING";
        case PET_STATE_ACTION:     return "ACTION";
        case PET_STATE_ERROR:      return "ERROR";
        default:                   return "UNKNOWN";
    }
}

const char* pet_emotion_to_str(pet_emotion_t emotion)
{
    switch (emotion) {
        case PET_EMOTION_NEUTRAL:   return "NEUTRAL";
        case PET_EMOTION_HAPPY:     return "HAPPY";
        case PET_EMOTION_SAD:       return "SAD";
        case PET_EMOTION_ANGRY:     return "ANGRY";
        case PET_EMOTION_SURPRISED: return "SURPRISED";
        case PET_EMOTION_SLEEPY:    return "SLEEPY";
        case PET_EMOTION_CURIOUS:   return "CURIOUS";
        case PET_EMOTION_CONFUSED:  return "CONFUSED";
        case PET_EMOTION_LOVING:    return "LOVING";
        default:                    return "UNKNOWN";
    }
}

const char* pet_command_to_str(pet_command_type_t cmd)
{
    switch (cmd) {
        case PET_CMD_NONE:            return "NONE";
        case PET_CMD_LOOK_AT:         return "LOOK_AT";
        case PET_CMD_MOVE_SERVO:      return "MOVE_SERVO";
        case PET_CMD_PLAY_SOUND:      return "PLAY_SOUND";
        case PET_CMD_SPEAK:           return "SPEAK";
        case PET_CMD_SHOW_EMOTION:    return "SHOW_EMOTION";
        case PET_CMD_SET_EYE_PATTERN: return "SET_EYE_PATTERN";
        case PET_CMD_SLEEP:           return "SLEEP";
        case PET_CMD_WAKE:            return "WAKE";
        case PET_CMD_SET_VOLUME:      return "SET_VOLUME";
        case PET_CMD_CALIBRATE:       return "CALIBRATE";
        default:                      return "UNKNOWN";
    }
}

/* ============================================================================
 * Stub Task Implementations (to be replaced with real implementations)
 * ============================================================================ */

void task_audio_capture(void* pvParameters)
{
    ESP_LOGI(TAG, "Audio capture task started on core %d", xPortGetCoreID());

    // TODO: Initialize I2S microphone
    // drv_i2s_mic_start();

    while (1) {
        // TODO: Read from I2S, push to ring buffer
        // size_t bytes_read = 0;
        // i2s_read(PET_I2S_MIC_PORT, buffer, sizeof(buffer), &bytes_read, portMAX_DELAY);
        // xRingbufferSend(pet_audio_capture_ringbuf, buffer, bytes_read, 0);

        // TODO: Simple VAD - compute RMS, set voice detected event
        // if (rms > threshold) xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_VOICE_DETECTED);

        vTaskDelay(PET_MS_TO_TICKS(10));
    }
}

void task_audio_playback(void* pvParameters)
{
    ESP_LOGI(TAG, "Audio playback task started on core %d", xPortGetCoreID());

    // TODO: Initialize I2S amplifier
    // drv_i2s_amp_start();

    pet_audio_frame_t* frame = NULL;
    while (1) {
        if (xQueueReceive(pet_audio_playback_queue, &frame, PET_MS_TO_TICKS(100)) == pdTRUE) {
            // TODO: Write frame to I2S
            // i2s_write(PET_I2S_AMP_PORT, frame->buffer, frame->samples * 2, &bytes_written, portMAX_DELAY);

            // TODO: Free frame when done
            // free(frame->buffer);
            // free(frame);
        }

        // TODO: Check for playback complete event
    }
}

void task_servos(void* pvParameters)
{
    ESP_LOGI(TAG, "Servo task started on core %d", xPortGetCoreID());

    // TODO: Initialize LEDC for servos
    // drv_servo_init();

    pet_command_t cmd;
    while (1) {
        if (xQueueReceive(pet_cmd_queue, &cmd, PET_MS_TO_TICKS(50)) == pdTRUE) {
            switch (cmd.type) {
                case PET_CMD_LOOK_AT:
                    // TODO: Convert x,y to servo angles, move smoothly
                    break;
                case PET_CMD_MOVE_SERVO:
                    // TODO: Move specific servo to angle
                    break;
                case PET_CMD_SLEEP:
                    // TODO: Move to sleep position, detach
                    break;
                default:
                    break;
            }
        }

        // TODO: Update servo positions for smooth movement
        // drv_servo_update();

        vTaskDelay(PET_MS_TO_TICKS(20));  // 50Hz update rate
    }
}

void task_display(void* pvParameters)
{
    ESP_LOGI(TAG, "Display task started on core %d", xPortGetCoreID());

    // TODO: Initialize SSD1306
    // drv_ssd1306_init();

    pet_command_t cmd;
    while (1) {
        if (xQueueReceive(pet_cmd_queue, &cmd, PET_MS_TO_TICKS(100)) == pdTRUE) {
            switch (cmd.type) {
                case PET_CMD_SHOW_EMOTION:
                    // TODO: Set emotion expression
                    break;
                case PET_CMD_SET_EYE_PATTERN:
                    // TODO: Set eye pattern
                    break;
                default:
                    break;
            }
        }

        // TODO: Render idle animations (blinking, breathing, etc.)
        // drv_ssd1306_render();

        vTaskDelay(PET_MS_TO_TICKS(50));  // ~20 FPS
    }
}

void task_touch(void* pvParameters)
{
    ESP_LOGI(TAG, "Touch task started on core %d", xPortGetCoreID());

    // TODO: Initialize MPR121
    // drv_mpr121_init();

    while (1) {
        // TODO: Poll MPR121 for touch events
        // pet_touch_data_t touch_data = drv_mpr121_read();

        // if (touch_data.event != PET_TOUCH_EVENT_NONE) {
        //     xQueueSend(pet_touch_queue, &touch_data, 0);
        //     xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_TOUCH_EVENT);
        // }

        vTaskDelay(PET_MS_TO_TICKS(50));  // 20Hz polling
    }
}

void task_ai_inference(void* pvParameters)
{
    ESP_LOGI(TAG, "AI inference task started on core %d", xPortGetCoreID());

    // TODO: Load models from SD card
    // wake_word_init(PET_MODEL_WAKE_WORD);
    // whisper_init(PET_MODEL_WHISPER);
    // llama_init(PET_MODEL_LLM);
    // piper_init(PET_MODEL_TTS);

    while (1) {
        // TODO: Wait for wake word event
        // EventBits_t bits = xEventGroupWaitBits(pet_state_events,
        //     PET_EVENT_BIT_WAKE_WORD, pdTRUE, pdFALSE, portMAX_DELAY);

        // TODO: Pipeline: Capture audio -> STT -> LLM -> TTS -> Playback
        // 1. Record audio until silence
        // 2. Run STT (whisper.cpp)
        // 3. Parse intent / Run LLM
        // 4. Generate TTS (Piper)
        // 5. Queue audio for playback

        vTaskDelay(PET_MS_TO_TICKS(100));
    }
}

void task_sd_logger(void* pvParameters)
{
    ESP_LOGI(TAG, "SD logger task started on core %d", xPortGetCoreID());

    // TODO: Initialize LittleFS on SD
    // fs_manager_init();

    while (1) {
        // TODO: Process log queue, write to SD
        // logger_process_queue();

        vTaskDelay(PET_MS_TO_TICKS(1000));
    }
}

void task_power_mgmt(void* pvParameters)
{
    ESP_LOGI(TAG, "Power management task started on core %d", xPortGetCoreID());

    // TODO: Initialize battery monitor
    // drv_battery_init();

    while (1) {
        // TODO: Read battery voltage
        // pet_battery_state_t battery = drv_battery_read();

        // TODO: Check for low/critical battery
        // if (battery.critical_battery) {
        //     xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_BATTERY_CRITICAL);
        //     pet_system_shutdown();
        // } else if (battery.low_battery) {
        //     xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_BATTERY_LOW);
        // }

        // TODO: Handle deep sleep wake sources
        // esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

        vTaskDelay(PET_MS_TO_TICKS(PET_BATTERY_CHECK_INTERVAL_MS));
    }
}