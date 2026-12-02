#ifndef DRV_SDCARD_H
#define DRV_SDCARD_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * SD Card Driver with LittleFS
 * ============================================================================ */

typedef struct {
    uint64_t total_bytes;
    uint64_t free_bytes;
    uint64_t used_bytes;
} sdcard_info_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_sdcard_init(void);
esp_err_t drv_sdcard_deinit(void);

/* ============================================================================
 * Mount / Unmount
 * ============================================================================ */

esp_err_t drv_sdcard_mount(void);
esp_err_t drv_sdcard_unmount(void);
bool drv_sdcard_is_mounted(void);

/* ============================================================================
 * File Operations (LittleFS)
 * ============================================================================ */

esp_err_t drv_sdcard_format(void);

esp_err_t drv_sdcard_write_file(const char* path, const void* data, size_t len);
esp_err_t drv_sdcard_read_file(const char* path, void* buffer, size_t max_len, size_t* len_read);
esp_err_t drv_sdcard_append_file(const char* path, const void* data, size_t len);
esp_err_t drv_sdcard_delete_file(const char* path);
esp_err_t drv_sdcard_rename_file(const char* old_path, const char* new_path);
bool drv_sdcard_file_exists(const char* path);
uint32_t drv_sdcard_get_file_size(const char* path);

/* Directory operations */
esp_err_t drv_sdcard_create_dir(const char* path);
esp_err_t drv_sdcard_list_dir(const char* path, char*** entries, size_t* count);
void drv_sdcard_free_dir_list(char** entries, size_t count);

/* ============================================================================
 * Model File Management
 * ============================================================================ */

esp_err_t drv_sdcard_ensure_model_dirs(void);
esp_err_t drv_sdcard_get_model_path(const char* model_name, char* path, size_t max_len);
bool drv_sdcard_model_exists(const char* model_name);
uint32_t drv_sdcard_get_model_size(const char* model_name);

/* ============================================================================
 * Logging Support (append-only, rotating)
 * ============================================================================ */

typedef struct {
    char base_path[64];
    uint32_t max_file_size;
    uint32_t max_files;
    uint32_t current_file_num;
    uint32_t current_file_size;
} sdcard_log_t;

esp_err_t drv_sdcard_log_init(sdcard_log_t* log, const char* base_path, uint32_t max_file_size, uint32_t max_files);
esp_err_t drv_sdcard_log_write(sdcard_log_t* log, const char* data, size_t len);
esp_err_t drv_sdcard_log_rotate(sdcard_log_t* log);

/* ============================================================================
 * Info
 * ============================================================================ */

esp_err_t drv_sdcard_get_info(sdcard_info_t* info);
const char* drv_sdcard_get_mount_point(void);

#ifdef __cplusplus
}
#endif

#endif // DRV_SDCARD_H