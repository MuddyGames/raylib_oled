// The game: everything it knows, and the five things it does each run
//
//   GameInit
//   GameInput
//   GameUpdate
//   GameDraw
//   GameQuit

#pragma once

#include <stdbool.h>
#include "raylib.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define TARGET_FPS 30 // the OLED's I2C write takes ~23 ms, so 30 is about the limit
#define HUD_HEIGHT 11 // score line along the top

typedef struct {
	bool up;
	bool down;
	bool left;
	bool right;
} GameInputState;

typedef struct {
	GameInputState input;
	Rectangle player;
	Rectangle coin;
	float speed;
	int score;
} Game;

void GameInit(Game *game);
void GameInput(Game *game);
void GameUpdate(Game *game, float dt);
void GameDraw(const Game *game);
void GameQuit(Game *game);