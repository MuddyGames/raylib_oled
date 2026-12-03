// Start-up: OLED and buttons, then the game in its own task
//
// ESP-IDF starts at app_main(), not main(). The game in game.c keeps its
// normal raylib main(), so the same file builds on the desktop too.

#include <stddef.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"

#include "esp_raylib.h"
#include "board_config.h"
#include "oled.h"
#include "input.h"

int main(void); // game.c

static void raylib_task(void *arg)
{
	(void)arg;
	main();
	vTaskDelete(NULL);
}

void app_main(void)
{
	oled_init();
	InputInit();

	const esp_raylib_display_config_t display_config = {
		.chunk_rows = 0,                // whole frame per flush: the OLED takes it in one I2C write
		.mirror = ESP_RAYLIB_MIRROR_Y,  // row 0 is the top of the screen
		.flush_cb = oled_flush,
	};
	ESP_ERROR_CHECK(esp_raylib_add_display(&display_config) != NULL ? ESP_OK : ESP_FAIL);

	ESP_ERROR_CHECK(xTaskCreate(raylib_task, "raylib", RAYLIB_TASK_STACK, NULL, 5, NULL) == pdPASS
	                    ? ESP_OK : ESP_FAIL);
}
