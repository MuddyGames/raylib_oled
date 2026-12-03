// Collect the coins: a plain raylib game for the 128 x 64 OLED
//
// Up, down, left and right buttons move the square (arrow keys or WASD on the
// desktop). Touch the coin to score.
//
// The OLED is black and white: anything but very dark colours lights up.
// So draw on BLACK, and tell things apart by shape, not colour.

#include "raylib.h"
#include "platform.h" // after raylib.h: on the ESP32, IsKeyDown() reads the buttons
#include "game.h"

void GameInit(Game *game)
{
    *game = (Game){
        .player = {10, 34, 8, 8},
        .coin = {100, 36, 6, 6},
        .speed = 60.0f, // pixels per second
        .score = 0,
    };
}

void GameInput(Game *game)
{
    game->input = (GameInputState){
        .up = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W),
        .down = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S),
        .left = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A),
        .right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D),
    };
}

void GameUpdate(Game *game, float dt)
{
    Rectangle *player = &game->player;
    const float step = game->speed * dt; // the same speed whatever the frame rate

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

void GameDraw(const Game *game)
{
    ClearBackground(BLACK);
    DrawText(TextFormat("SCORE %d", game->score), 2, 1, 10, WHITE);
    DrawText(TextFormat("FPS: %d", GetFPS()), 85, 1, 10, WHITE);
    DrawLine(0, HUD_HEIGHT, SCREEN_WIDTH, HUD_HEIGHT, WHITE);
    DrawRectangleRec(game->player, WHITE);      // the player: solid
    DrawRectangleLinesEx(game->coin, 1, WHITE); // the coin: outline only
}

void GameQuit(Game *game)
{
    (void)game; // nothing loaded yet: textures and sounds would be unloaded here
}