#ifndef STORAGE_LOGGER_H
#define STORAGE_LOGGER_H

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Async Logger (SD Card + Ring Buffer)
 * ============================================================================ */

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_ERROR = 3,
    LOG_LEVEL_CRITICAL = 4
} log_level_t;

typedef struct {
    char tag[16];
    log_level_t level;
    uint32_t timestamp_ms;
    char message[256];
} log_entry_t;

typedef void (*log_output_cb_t)(const log_entry_t* entry, void* user_ctx);

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t storage_logger_init(void);
esp_err_t storage_logger_deinit(void);

/* ============================================================================
 * Configuration
 * ============================================================================ */

esp_err_t storage_logger_set_level(log_level_t level);
log_level_t storage_logger_get_level(void);
esp_err_t storage_logger_set_tag_level(const char* tag, log_level_t level);
esp_err_t storage_logger_set_output_callback(log_output_cb_t callback, void* user_ctx);

/* ============================================================================
 * Logging Functions
 * ============================================================================ */

esp_err_t storage_logger_log(log_level_t level, const char* tag, const char* format, ...);
esp_err_t storage_logger_logv(log_level_t level, const char* tag, const char* format, va_list args);

/* Convenience macros */
#define STORAGE_LOG_DEBUG(tag, fmt, ...) \
    storage_logger_log(LOG_LEVEL_DEBUG, tag, fmt, ##__VA_ARGS__)

#define STORAGE_LOG_INFO(tag, fmt, ...) \
    storage_logger_log(LOG_LEVEL_INFO, tag, fmt, ##__VA_ARGS__)

#define STORAGE_LOG_WARN(tag, fmt, ...) \
    storage_logger_log(LOG_LEVEL_WARN, tag, fmt, ##__VA_ARGS__)

#define STORAGE_LOG_ERROR(tag, fmt, ...) \
    storage_logger_log(LOG_LEVEL_ERROR, tag, fmt, ##__VA_ARGS__)

#define STORAGE_LOG_CRITICAL(tag, fmt, ...) \
    storage_logger_log(LOG_LEVEL_CRITICAL, tag, fmt, ##__VA_ARGS__)

/* ============================================================================
 * Structured Logging (for analysis)
 * ============================================================================ */

esp_err_t storage_logger_log_interaction(const char* user_input, const char* response,
                                          pet_emotion_t emotion, uint32_t latency_ms);
esp_err_t storage_logger_log_performance(const char* operation, uint32_t duration_ms,
                                          uint32_t heap_free, uint32_t heap_min);
esp_err_t storage_logger_log_sensor(const char* sensor, float value, const char* unit);
esp_err_t storage_logger_log_state_change(pet_state_t from, pet_state_t to);
esp_err_t storage_logger_log_error(const char* component, int error_code, const char* message);

/* ============================================================================
 * Log Management
 * ============================================================================ */

esp_err_t storage_logger_flush(void);
esp_err_t storage_logger_rotate(void);
esp_err_t storage_logger_get_stats(uint32_t* entries_written, uint32_t* entries_dropped,
                                    uint32_t* bytes_written, uint32_t* current_file_size);

/* ============================================================================
 * Query
 * ============================================================================ */

esp_err_t storage_logger_query_logs(uint32_t start_ms, uint32_t end_ms,
                                     log_level_t min_level, const char* tag_filter,
                                     log_entry_t* entries, size_t max_entries, size_t* count);

#ifdef __cplusplus
}
#endif

#endif // STORAGE_LOGGER_H