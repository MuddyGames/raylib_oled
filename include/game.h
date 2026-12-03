#ifndef GAME_H
#define GAME_H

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
} GameData;

void GameInit(GameData *game);
void GameInput(GameData *game);
void GameUpdate(GameData *game, float deltaTime);
void GameDraw(const GameData *game);
void GameQuit(GameData *game);

#endif // GAME_H