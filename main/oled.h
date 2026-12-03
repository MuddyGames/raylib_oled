// SSD1306 OLED as the display raylib renders to
#pragma once

#include <stdint.h>
#include "esp_raylib.h"

// Start the I2C bus and switch the panel on
void oled_init(void);

// raylib's flush callback: turns a finished frame into on/off pixels and sends it
void oled_flush(esp_raylib_display_handle_t display, const void *pixels,
                uint16_t x, uint16_t y, uint16_t w, uint16_t h, void *user_data);
