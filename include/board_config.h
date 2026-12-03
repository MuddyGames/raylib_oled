// Wiring for the LAFVIN ESP32 kit. Change a pin here and rebuild.
#pragma once

// SSD1306 OLED, 128 x 64, I2C
#define OLED_SDA_GPIO 21
#define OLED_SCL_GPIO 22
#define OLED_I2C_ADDR 0x3C
#define OLED_I2C_HZ 400000 // a full frame takes about 23 ms at this speed
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// Push buttons: pin to one leg, GND to the diagonally opposite leg.
// The internal pull-ups hold each pin high; a press pulls it low.
// -1 means not fitted. Spare pins on the 3V3 side: D4 and D23.
#define BUTTON_UP_GPIO 16      // RX2
#define BUTTON_DOWN_GPIO 17    // TX2
#define BUTTON_LEFT_GPIO 18    // D18
#define BUTTON_RIGHT_GPIO 19   // D19
#define BUTTON_ACTION_GPIO -1  // e.g. 4 (D4): KEY_SPACE and KEY_ENTER
#define BUTTON_RESTART_GPIO -1 // e.g. 23 (D23): KEY_R

// The software renderer needs a deep stack on the task that calls raylib
#define RAYLIB_TASK_STACK (64 * 1024)
