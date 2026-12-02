#ifndef STORAGE_MEMORY_H
#define STORAGE_MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_types.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Memory & Personality Store
 * Manages pet personality, memories, and learned facts
 * ============================================================================ */

/* Personality traits (0-100 each) */
typedef struct {
    char name[32];
    uint8_t happiness;       // Base mood
    uint8_t energy;          // Activity level
    uint8_t curiosity;       // Exploration drive
    uint8_t sociability;     // Interaction desire
    uint8_t playfulness;     // Game interest
    uint8_t obedience;       // Command following
    int8_t mood;             // Current mood (-100 to +100)
    uint32_t last_interaction_ms;
    uint32_t total_interactions;
    char version[16];
} pet_personality_t;

/* Memory entry */
typedef struct {
    char id[32];
    uint32_t timestamp_ms;
    char type[16];          // "interaction", "fact", "preference", "event"
    char summary[128];
    char detail[512];
    int8_t emotional_valence;  // -100 to +100
    uint8_t importance;        // 0-255
} pet_memory_t;

/* Learned fact about user */
typedef struct {
    char key[64];
    char value[256];
    uint32_t learned_time_ms;
    uint32_t last_reinforced_ms;
    uint8_t confidence;       // 0-255
} pet_learned_fact_t;

/* Daily schedule entry */
typedef struct {
    char id[32];
    uint8_t days_mask;        // Bit 0=Mon ... Bit 6=Sun
    uint32_t time_ms;         // Time of day in ms from midnight
    char action[64];          // "wake", "sleep", "checkin", "play", "remind"
    char params[128];
    bool enabled;
} pet_schedule_entry_t;

/* ============================================================================
 * Personality
 * ============================================================================ */

esp_err_t storage_memory_load_personality(pet_personality_t* personality);
esp_err_t storage_memory_save_personality(const pet_personality_t* personality);
esp_err_t storage_memory_reset_personality(void);
esp_err_t storage_memory_update_mood(int8_t delta);
esp_err_t storage_memory_record_interaction(void);

/* ============================================================================
 * Memories
 * ============================================================================ */

esp_err_t storage_memory_add_memory(const pet_memory_t* memory);
esp_err_t storage_memory_get_recent_memories(pet_memory_t* memories, size_t max_count, uint32_t since_ms);
esp_err_t storage_memory_search_memories(const char* query, pet_memory_t* results, size_t max_results);
esp_err_t storage_memory_delete_memory(const char* id);
esp_err_t storage_memory_cleanup_old_memories(uint32_t max_age_ms, uint8_t min_importance);
uint32_t storage_memory_get_memory_count(void);

/* ============================================================================
 * Learned Facts
 * ============================================================================ */

esp_err_t storage_memory_learn_fact(const char* key, const char* value, uint8_t confidence);
esp_err_t storage_memory_get_fact(const char* key, char* value, size_t max_len, uint8_t* confidence);
esp_err_t storage_memory_update_fact(const char* key, const char* value, uint8_t confidence);
esp_err_t storage_memory_delete_fact(const char* key);
esp_err_t storage_memory_list_facts(pet_learned_fact_t* facts, size_t max_count);

/* ============================================================================
 * Schedule
 * ============================================================================ */

esp_err_t storage_memory_add_schedule(const pet_schedule_entry_t* entry);
esp_err_t storage_memory_get_schedule(pet_schedule_entry_t* entries, size_t max_count);
esp_err_t storage_memory_get_next_schedule(uint32_t current_time_ms, pet_schedule_entry_t* next);
esp_err_t storage_memory_delete_schedule(const char* id);
esp_err_t storage_memory_enable_schedule(const char* id, bool enabled);

/* ============================================================================
 * Context for AI (personality + recent memories + facts)
 * ============================================================================ */

typedef struct {
    pet_personality_t personality;
    pet_memory_t recent_memories[10];
    size_t num_recent_memories;
    pet_learned_fact_t known_facts[20];
    size_t num_known_facts;
} pet_ai_context_t;

esp_err_t storage_memory_build_ai_context(pet_ai_context_t* context, const char* current_topic);

/* ============================================================================
 * Export / Import (for backup)
 * ============================================================================ */

esp_err_t storage_memory_export_all(char** json_output);
esp_err_t storage_memory_import_all(const char* json_input);

#ifdef __cplusplus
}
#endif

#endif // STORAGE_MEMORY_H