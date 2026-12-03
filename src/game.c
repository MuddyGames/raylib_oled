// Collect the coins: a plain raylib game for the 128 x 64 OLED
//
// Up, down, left and right buttons move the square (arrow keys or WASD on the
// desktop). Touch the coin to score.
//
// The OLED is black and white: anything but very dark colours lights up.
// So draw on BLACK, and tell things apart by shape, not colour.

#include "raylib.h"
#include "platform.h" // after raylib.h: buttons as keys on the ESP32, a bigger window on the desktop
#include "game.h"     // the game itself, in its own file

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define HUD_HEIGHT 11 // score line along the top

int main(void)
{
	InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "raylib_oled");
	SetTargetFPS(30); // the OLED's I2C write takes ~23 ms, so 30 is about the limit

	Rectangle player = {10, 34, 8, 8};
	Rectangle coin = {100, 36, 6, 6};
	const float speed = 60.0f; // pixels per second
	int score = 0;

	while (!WindowShouldClose()) {
		const float dt = GetFrameTime();

		// Move
		if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) player.x += speed * dt;
		if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) player.x -= speed * dt;
		if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) player.y += speed * dt;
		if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) player.y -= speed * dt;

		// Stay on screen, below the score line
		if (player.x < 0) player.x = 0;
		if (player.x > SCREEN_WIDTH - player.width) player.x = SCREEN_WIDTH - player.width;
		if (player.y < HUD_HEIGHT + 1) player.y = HUD_HEIGHT + 1;
		if (player.y > SCREEN_HEIGHT - player.height) player.y = SCREEN_HEIGHT - player.height;

		// Score, and move the coin somewhere new
		if (CheckCollisionRecs(player, coin)) {
			score++;
			coin.x = (float)GetRandomValue(0, SCREEN_WIDTH - (int)coin.width);
			coin.y = (float)GetRandomValue(HUD_HEIGHT + 1, SCREEN_HEIGHT - (int)coin.height);
		}

		BeginDrawing();
		ClearBackground(BLACK);
		DrawText(TextFormat("FPS: %d", GetFPS()), 85, 1, 10, WHITE);
		DrawText(TextFormat("SCORE %d", score), 2, 1, 10, WHITE);
		DrawLine(0, HUD_HEIGHT, SCREEN_WIDTH, HUD_HEIGHT, WHITE);
		DrawRectangleRec(player, WHITE);     // the player: solid
		DrawRectangleRec(coin, GOLD);        // the coin: solid
		// DrawRectangleLinesEx(coin, 1, GOLD); // the coin: outline only
		EndDrawing();
	}

	CloseWindow();
	return 0;
}
