// Collect Coins
// raylib game for 128 x 64 OLED
//
// Up, down, left and right buttons move Player square
// (arrow keys or WASD on desktop)
// Touch a coin to score.
//
// OLED is black and white: anything but very dark colours lights up.
// So draw on BLACK, and tell things apart by shape, not colour.

#include "raylib.h"
#include "platform.h" // after raylib.h: on the ESP32, IsKeyDown() reads the buttons
#include "game.h"

void GameInit(GameData *game)
{
	// Player rectangle
	game->player.x = 10.0f;
	game->player.y = 34.0f;
	game->player.width = 8.0f;
	game->player.height = 8.0f;

	// Coin rectangle
	game->coin.x = 100.0f;
	game->coin.y = 36.0f;
	game->coin.width = 6.0f;
	game->coin.height = 6.0f;

	game->speed = 60.0f; // pixels per second
	game->score = 0;
}

// TODO: Command pattern: GameInput() is the command, GameData is the receiver
void GameInput(GameData *game)
{
	game->input.up = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);
	game->input.down = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);
	game->input.left = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
	game->input.right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
}

// TODO: FSM and GSM patterns
void GameUpdate(GameData *game, float deltaTime)
{
	Rectangle *player = &game->player;
	const float step = game->speed * deltaTime; // the same speed whatever the frame rate

	// Move
	if (game->input.right) player->x += step;
	if (game->input.left) player->x -= step;
	if (game->input.down) player->y += step;
	if (game->input.up) player->y -= step;

	// Stay on screen, below the score line
	if (player->x < 0) player->x = 0;
	if (player->x > SCREEN_WIDTH - player->width) player->x = SCREEN_WIDTH - player->width;
	if (player->y < HUD_HEIGHT + 1) player->y = HUD_HEIGHT + 1;
	if (player->y > SCREEN_HEIGHT - player->height) player->y = SCREEN_HEIGHT - player->height;

	// Score, and move the coin somewhere new
	if (CheckCollisionRecs(*player, game->coin)) {
		game->score++;
		game->coin.x = (float)GetRandomValue(0, SCREEN_WIDTH - (int)game->coin.width);
		game->coin.y = (float)GetRandomValue(HUD_HEIGHT + 1, SCREEN_HEIGHT - (int)game->coin.height);
	}
}

// TODO: Drawing sprites maybe too much for the ESP32, but we could draw a player and coin shape instead of rectangles
// Avoid drawing text every frame, as it is slow on the ESP32. 
// Draw text only when the score changes, and draw FPS only every second or so.	
// Ideally only draw what changes, but that is more complex to implement.
void GameDraw(const GameData *game)
{
	// TODO: Split into proper draw functions for HUD, player, coin, etc.
	// Mediator Pattern: GameDraw() calls DrawHUD(), DrawPlayer(), DrawCoin(), etc.
	ClearBackground(BLACK);
	DrawText(TextFormat("SCORE %d", game->score), 2, 1, 10, WHITE);
	DrawText(TextFormat("FPS: %d", GetFPS()), 85, 1, 10, WHITE);
	DrawLine(0, HUD_HEIGHT, SCREEN_WIDTH, HUD_HEIGHT, WHITE);
	DrawRectangleRec(game->player, WHITE);      // Player: solid
	DrawRectangleLinesEx(game->coin, 1, WHITE); // Coin: outline only
}

void GameQuit(GameData *game)
{
	// Cleanup code here
	(void)game;