#ifndef STORAGE_FS_H
#define STORAGE_FS_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * LittleFS Storage Manager
 * Handles persistent storage on SD card
 * ============================================================================ */

typedef struct {
    uint32_t total_size;
    uint32_t used_size;
    uint32_t free_size;
    uint32_t block_size;
    uint32_t block_count;
} storage_info_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t storage_fs_init(void);
esp_err_t storage_fs_deinit(void);
esp_err_t storage_fs_format(void);
esp_err_t storage_fs_mount(void);
esp_err_t storage_fs_unmount(void);
bool storage_fs_is_mounted(void);

/* ============================================================================
 * File Operations
 * ============================================================================ */

esp_err_t storage_fs_write(const char* path, const void* data, size_t len);
esp_err_t storage_fs_read(const char* path, void* buffer, size_t max_len, size_t* len_read);
esp_err_t storage_fs_append(const char* path, const void* data, size_t len);
esp_err_t storage_fs_delete(const char* path);
esp_err_t storage_fs_rename(const char* old_path, const char* new_path);
bool storage_fs_exists(const char* path);
uint32_t storage_fs_get_size(const char* path);

/* Directory operations */
esp_err_t storage_fs_mkdir(const char* path);
esp_err_t storage_fs_list_dir(const char* path, char*** entries, size_t* count);
void storage_fs_free_list(char** entries, size_t count);

/* ============================================================================
 * JSON Config Helpers
 * ============================================================================ */

esp_err_t storage_fs_write_json(const char* path, const char* json_str);
esp_err_t storage_fs_read_json(const char* path, char** json_str);
esp_err_t storage_fs_update_json(const char* path, const char* key, const char* value);

/* ============================================================================
 * Info
 * ============================================================================ */

esp_err_t storage_fs_get_info(storage_info_t* info);
const char* storage_fs_get_mount_point(void);

/* ============================================================================
 * Standard Paths
 * ============================================================================ */

#define STORAGE_PATH_PERSONALITY    "/sdcard/personality.json"
#define STORAGE_PATH_SCHEDULE       "/sdcard/schedule.json"
#define STORAGE_PATH_MEMORIES_DIR   "/sdcard/memories/"
#define STORAGE_PATH_LEARNED_DIR    "/sdcard/learned/"
#define STORAGE_PATH_LOGS_DIR       "/sdcard/logs/"
#define STORAGE_PATH_MODELS_DIR     "/sdcard/models/"

esp_err_t storage_fs_ensure_standard_dirs(void);

#ifdef __cplusplus
}
#endif

#endif // STORAGE_FS_H