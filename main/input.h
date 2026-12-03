// The push buttons as raylib keys
//
// espressif/raylib has no keyboard, so on the ESP32 this file reroutes
// IsKeyDown() and friends to the buttons, and EndDrawing() reads them once a
// frame, as raylib itself does on the desktop. A game includes it after
// raylib.h and keeps using KEY_UP, KEY_W and so on unchanged.
//
// On the desktop it does nothing, so the same game.c builds against the
// normal raylib with the keyboard.
#pragma once

#include "raylib.h"

#ifdef ESP_PLATFORM
#include <stdbool.h>

void InputInit(void);           // set up the button pins (main.c calls it)
void InputPoll(void);           // read the buttons: once a frame
bool InputKeyDown(int key);     // held now
bool InputKeyPressed(int key);  // went down this frame
bool InputKeyReleased(int key); // came up this frame

#define IsKeyDown(key) InputKeyDown(key)
#define IsKeyUp(key) (!InputKeyDown(key))
#define IsKeyPressed(key) InputKeyPressed(key)
#define IsKeyReleased(key) InputKeyReleased(key)

// A macro can use its own name: the inner EndDrawing() is the real one
#define EndDrawing() (EndDrawing(), InputPoll())
#endif
