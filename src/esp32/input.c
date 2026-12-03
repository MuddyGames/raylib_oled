// Buttons to raylib keys: see platform.h

#include <stdbool.h>
#include <stddef.h>

#include "driver/gpio.h"

#include "board_config.h"
#include "platform.h"

// Each button stands for two keys, so arrow-key and WASD games both work
typedef struct {
	int gpio;
	int key;
	int alias;
	bool down;
	bool was_down;
} button_t;

static button_t s_buttons[] = {
	{.gpio = BUTTON_UP_GPIO, .key = KEY_UP, .alias = KEY_W},
	{.gpio = BUTTON_DOWN_GPIO, .key = KEY_DOWN, .alias = KEY_S},
	{.gpio = BUTTON_LEFT_GPIO, .key = KEY_LEFT, .alias = KEY_A},
	{.gpio = BUTTON_RIGHT_GPIO, .key = KEY_RIGHT, .alias = KEY_D},
	{.gpio = BUTTON_ACTION_GPIO, .key = KEY_SPACE, .alias = KEY_ENTER},
	{.gpio = BUTTON_RESTART_GPIO, .key = KEY_R, .alias = KEY_R},
};
#define BUTTON_COUNT (sizeof s_buttons / sizeof s_buttons[0])

void InputInit(void)
{
	for (size_t i = 0; i < BUTTON_COUNT; i++) {
		if (s_buttons[i].gpio < 0) {
			continue;
		}
		const gpio_config_t config = {
			.pin_bit_mask = 1ULL << s_buttons[i].gpio,
			.mode = GPIO_MODE_INPUT,
			.pull_up_en = GPIO_PULLUP_ENABLE,
		};
		ESP_ERROR_CHECK(gpio_config(&config));
	}
}

// Reading once a frame (about every 33 ms at 30 FPS) also rides out switch bounce
void InputPoll(void)
{
	for (size_t i = 0; i < BUTTON_COUNT; i++) {
		button_t *b = &s_buttons[i];
		b->was_down = b->down;
		b->down = b->gpio >= 0 && gpio_get_level(b->gpio) == 0; // pressed pulls low
	}
}

static const button_t *find(int key)
{
	for (size_t i = 0; i < BUTTON_COUNT; i++) {
		if (s_buttons[i].gpio >= 0 && (s_buttons[i].key == key || s_buttons[i].alias == key)) {
			return &s_buttons[i];
		}
	}
	return NULL;
}

bool InputKeyDown(int key)
{
	const button_t *b = find(key);
	return b && b->down;
}

bool InputKeyPressed(int key)
{
	const button_t *b = find(key);
	return b && b->down && !b->was_down;
}

bool InputKeyReleased(int key)
{
	const button_t *b = find(key);
	return b && !b->down && b->was_down;
}
