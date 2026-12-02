#ifndef DRV_SSD1306_H
#define DRV_SSD1306_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "pet_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * SSD1306 Driver for Desktop Pet Robot
 * Uses U8g2 library for graphics
 * ============================================================================ */

typedef enum {
    SSD1306_COLOR_BLACK = 0,
    SSD1306_COLOR_WHITE = 1,
    SSD1306_COLOR_INVERT = 2
} ssd1306_color_t;

typedef struct {
    int16_t x, y;
    uint16_t w, h;
} ssd1306_rect_t;

/* ============================================================================
 * Initialization
 * ============================================================================ */

esp_err_t drv_ssd1306_init(void);
esp_err_t drv_ssd1306_deinit(void);

/* ============================================================================
 * Display Control
 * ============================================================================ */

esp_err_t drv_ssd1306_clear(void);
esp_err_t drv_ssd1306_clear_buffer(void);
esp_err_t drv_ssd1306_send_buffer(void);

esp_err_t drv_ssd1306_set_contrast(uint8_t contrast);
esp_err_t drv_ssd1306_set_invert(bool invert);
esp_err_t drv_ssd1306_set_flip(bool flip_horizontal, bool flip_vertical);
esp_err_t drv_ssd1306_sleep(bool sleep);

/* ============================================================================
 * Drawing Primitives
 * ============================================================================ */

esp_err_t drv_ssd1306_draw_pixel(int16_t x, int16_t y, ssd1306_color_t color);
esp_err_t drv_ssd1306_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, ssd1306_color_t color);
esp_err_t drv_ssd1306_draw_rect(int16_t x, int16_t y, uint16_t w, uint16_t h, ssd1306_color_t color);
esp_err_t drv_ssd1306_fill_rect(int16_t x, int16_t y, uint16_t w, uint16_t h, ssd1306_color_t color);
esp_err_t drv_ssd1306_draw_circle(int16_t x0, int16_t y0, uint16_t r, ssd1306_color_t color);
esp_err_t drv_ssd1306_fill_circle(int16_t x0, int16_t y0, uint16_t r, ssd1306_color_t color);
esp_err_t drv_ssd1306_draw_ellipse(int16_t x0, int16_t y0, uint16_t rx, uint16_t ry, ssd1306_color_t color);
esp_err_t drv_ssd1306_fill_ellipse(int16_t x0, int16_t y0, uint16_t rx, uint16_t ry, ssd1306_color_t color);

/* ============================================================================
 * Text Rendering
 * ============================================================================ */

esp_err_t drv_ssd1306_draw_str(int16_t x, int16_t y, const char* str);
esp_err_t drv_ssd1306_draw_utf8(int16_t x, int16_t y, const char* str);
esp_err_t drv_ssd1306_set_font(const void* font);
esp_err_t drv_ssd1306_set_font_mode(uint8_t mode);
esp_err_t drv_ssd1306_set_font_direction(uint8_t dir);
uint16_t drv_ssd1306_get_str_width(const char* str);
uint16_t drv_ssd1306_get_font_ascent(void);
uint16_t drv_ssd1306_get_font_descent(void);

/* ============================================================================
 * Pet-Specific Drawing Functions
 * ============================================================================ */

/* Eye drawing */
esp_err_t drv_ssd1306_draw_eye(int16_t cx, int16_t cy,
                                uint16_t eye_w, uint16_t eye_h,
                                uint16_t pupil_w, uint16_t pupil_h,
                                int16_t pupil_offset_x, int16_t pupil_offset_y,
                                bool eyelid_closed, uint8_t eyelid_progress);

/* Draw both eyes with expressions */
esp_err_t drv_ssd1306_draw_eyes(pet_emotion_t emotion,
                                 int16_t look_x, int16_t look_y,
                                 bool blinking, uint8_t blink_progress);

/* Draw status icons */
esp_err_t drv_ssd1306_draw_battery_icon(int16_t x, int16_t y, uint8_t percentage, bool charging);
esp_err_t drv_ssd1306_draw_wifi_icon(int16_t x, int16_t y, int8_t rssi);
esp_err_t drv_ssd1306_draw_volume_icon(int16_t x, int16_t y, uint8_t volume);
esp_err_t drv_ssd1306_draw_mic_icon(int16_t x, int16_t y, bool active);
esp_err_t drv_ssd1306_draw_sleep_icon(int16_t x, int16_t y, uint8_t progress);

/* Draw thinking/processing animation */
esp_err_t drv_ssd1306_draw_thinking(int16_t cx, int16_t cy, uint32_t anim_frame);

/* ============================================================================
 * Animation Helpers
 * ============================================================================ */

uint32_t drv_ssd1306_get_frame_count(void);
void drv_ssd1306_reset_frame_count(void);

#ifdef __cplusplus
}
#endif

#endif // DRV_SSD1306_H