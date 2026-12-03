// Makes plain raylib fit this board. Include it after raylib.h.
//
// ESP32: espressif/raylib has no keyboard, so IsKeyDown() and friends are
// rerouted to the push buttons, and EndDrawing() reads them once a frame, as
// raylib itself does on the desktop.
//
// Desktop: the game still draws a 128 x 64 screen, but into a texture that
// is shown DESKTOP_SCALE times bigger, so a tiny game gets a usable window.
//
// Either way game.c uses raylib unchanged: InitWindow(128, 64, ...),
// IsKeyDown(KEY_UP), BeginDrawing() and so on.
//
// How: a function-like macro can use its own name inside itself, and the
// inner one is the real raylib function. The helpers below are written before
// the macros, so they call the real raylib functions too.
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
#define EndDrawing() (EndDrawing(), InputPoll())

#else // desktop

#ifndef DESKTOP_SCALE
#define DESKTOP_SCALE 6 // 128 x 64 becomes a 768 x 384 window
#endif

static RenderTexture2D platform_screen;

static inline void PlatformInitWindow(int width, int height, const char *title)
{
	InitWindow(width * DESKTOP_SCALE, height * DESKTOP_SCALE, title);
	platform_screen = LoadRenderTexture(width, height); // point filtering: crisp pixels
}

static inline void PlatformBeginDrawing(void) { BeginTextureMode(platform_screen); }

static inline void PlatformEndDrawing(void)
{
	EndTextureMode();
	BeginDrawing();
	ClearBackground(BLACK);
	// Render textures are stored upside down: a negative height flips them back
	const Rectangle source = {0, 0, (float)platform_screen.texture.width,
	                          -(float)platform_screen.texture.height};
	const Rectangle dest = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
	DrawTexturePro(platform_screen.texture, source, dest, (Vector2){0, 0}, 0.0f, WHITE);
	EndDrawing();
}

static inline void PlatformCloseWindow(void)
{
	UnloadRenderTexture(platform_screen);
	CloseWindow();
}

#define InitWindow(width, height, title) PlatformInitWindow(width, height, title)
#define BeginDrawing() PlatformBeginDrawing()
#define EndDrawing() PlatformEndDrawing()
#define CloseWindow() PlatformCloseWindow()

#endif
