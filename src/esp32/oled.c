// SSD1306 OLED driver for espressif/raylib
//
// raylib draws in colour into its own buffer. When a frame is finished it
// calls oled_flush(), which decides for each pixel whether it is bright enough
// to light, packs the result into the SSD1306's layout and sends it over I2C.

#include <string.h>
#include <stdbool.h>

#include "sdkconfig.h"
#include "esp_err.h"
#include "driver/i2c_master.h"

#include "board_config.h"
#include "oled.h"

static i2c_master_dev_handle_t s_oled;

// 0x40 (pixel data follows) and then the whole screen. The SSD1306 stores the
// screen as 8 "pages" of 8 rows: one byte is a column of 8 pixels, top in bit 0.
static uint8_t s_frame[1 + OLED_WIDTH * OLED_HEIGHT / 8];

// 0x00 then up to 31 command bytes
static void send_commands(const uint8_t *commands, size_t count)
{
	uint8_t buffer[32];
	buffer[0] = 0x00;
	memcpy(buffer + 1, commands, count);
	ESP_ERROR_CHECK(i2c_master_transmit(s_oled, buffer, count + 1, 100));
}

void oled_init(void)
{
	const i2c_master_bus_config_t bus_config = {
		.i2c_port = -1,
		.sda_io_num = OLED_SDA_GPIO,
		.scl_io_num = OLED_SCL_GPIO,
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = 7,
		.flags.enable_internal_pullup = true, // the module has its own, these just help
	};
	i2c_master_bus_handle_t bus;
	ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

	const i2c_device_config_t device_config = {
		.dev_addr_length = I2C_ADDR_BIT_LEN_7,
		.device_address = OLED_I2C_ADDR,
		.scl_speed_hz = OLED_I2C_HZ,
	};
	ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &device_config, &s_oled));

	// The usual start-up for a 128 x 64 panel
	static const uint8_t init[] = {
		0xAE,       // display off
		0xD5, 0x80, // clock
		0xA8, 0x3F, // 64 rows
		0xD3, 0x00, // no vertical offset
		0x40,       // start at row 0
		0x8D, 0x14, // charge pump on (the module has no other supply for the panel)
		0x20, 0x00, // horizontal addressing: one write fills the screen left to right, page by page
		0xA1,       // column 127 on the left: with 0xC8, the right way up (use 0xA0 and 0xC0 to turn it over)
		0xC8,       // scan rows from the bottom
		0xDA, 0x12, // pin layout for 64 rows
		0x81, 0xCF, // contrast
		0xD9, 0xF1, // pre-charge
		0xDB, 0x40, // VCOMH
		0xA4,       // show the RAM contents
		0xA6,       // normal, not inverted
		0xAF,       // display on
	};
	send_commands(init, sizeof init);
}

// Is this pixel bright enough to light? Roughly a quarter of full brightness,
// weighted like the eye (green counts most), so dark backgrounds stay off.
#if CONFIG_RAYLIB_FRAMEBUFFER_FORMAT_RGB332
static inline bool pixel_on(const void *pixels, int index)
{
	const uint8_t p = ((const uint8_t *)pixels)[index];
	const int r = (p >> 5) & 7, g = (p >> 2) & 7, b = p & 3; // RRRGGGBB
	return r * 43 + g * 84 + b * 37 >= 250;                  // out of 1000
}
#elif CONFIG_RAYLIB_FRAMEBUFFER_FORMAT_RGB565
static inline bool pixel_on(const void *pixels, int index)
{
	const uint16_t p = ((const uint16_t *)pixels)[index];
	const int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31; // RRRRRGGGGGGBBBBB
	return r * 97 + g * 94 + b * 35 >= 2500;                     // out of ~10000
}
#else
#error "Set Component config > Raylib > framebuffer format to RGB332 or RGB565"
#endif

void oled_flush(esp_raylib_display_handle_t display, const void *pixels, uint16_t x, uint16_t y, uint16_t w,
                uint16_t h, void *user_data)
{
	(void)user_data;
	uint8_t *screen = s_frame + 1;

	// chunk_rows is 0 in main.c, so this is always the whole frame
	memset(screen, 0, OLED_WIDTH * OLED_HEIGHT / 8);
	for (int row = 0; row < h; row++) {
		const int sy = y + row;
		uint8_t *page = screen + (sy / 8) * OLED_WIDTH;
		const uint8_t bit = 1u << (sy & 7);
		for (int col = 0; col < w; col++) {
			if (pixel_on(pixels, row * w + col)) {
				page[x + col] |= bit;
			}
		}
	}

	// Write from the top-left corner, then the whole screen in one go
	static const uint8_t window[] = {
		0x21, 0, OLED_WIDTH - 1,      // columns
		0x22, 0, OLED_HEIGHT / 8 - 1, // pages
	};
	send_commands(window, sizeof window);
	s_frame[0] = 0x40;
	ESP_ERROR_CHECK(i2c_master_transmit(s_oled, s_frame, sizeof s_frame, 100));

	// The copy above was synchronous, so raylib can have its buffer back now
	esp_raylib_flush_ready(display);
}
