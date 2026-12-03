// Game loop: same on desktop and ESP32
//
// On the ESP32, src/esp32/main.c starts this main() in its own task.

#include "raylib.h"
#include "platform.h" // after raylib.h: buttons as keys on the ESP32, a bigger window on the desktop
#include "game.h"

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "LAFVIN ESP32 Game");
    SetTargetFPS(TARGET_FPS);

    Game game;
    GameInit(&game);

    while (!WindowShouldClose()) {
        GameInput(&game);
        GameUpdate(&game, GetFrameTime());

        BeginDrawing();
        GameDraw(&game);
        EndDrawing();
    }

    GameQuit(&game);
    CloseWindow();
    return 0;
}