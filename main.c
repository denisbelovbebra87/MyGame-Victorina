#include "raylib.h"
#include "scenes.h"
#include "common.h"

#define ESC_HOLD 3.0f   // честный аварийный выход: подержать Esc

int main(void)
{
    InitWindow(1280, 720, "My Game");
    ToggleBorderlessWindowed();                      // на весь экран, какой бы он ни был
    InitAudioDevice();
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);                            // Esc не закрывает окно мгновенно
    CommonInit();

    Scene scene = SCENE_MENU;
    float escHeld = 0;

    while (scene != SCENE_QUIT)
    {
        // крестик окна тоже ведёт в «прощание»
        if (WindowShouldClose() && scene != SCENE_EXIT)
        {
            ExitStart(scene);
            scene = SCENE_EXIT;
        }

        escHeld = IsKeyDown(KEY_ESCAPE) ? escHeld + GetFrameTime() : 0;
        if (escHeld >= ESC_HOLD) break;

        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();   // окно <-> весь экран
        UpdateView();

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode2D(gView);

        switch (scene)
        {
            case SCENE_MENU:     scene = MenuScene();     break;
            case SCENE_GAME:     scene = GameScene();     break;
            case SCENE_SETTINGS: scene = SettingsScene(); break;
            case SCENE_EXIT:     scene = ExitScene();     break;
            default: break;
        }

        if (escHeld > 0.4f)
        {
            DrawRectangle(0, 444, (int)(800*escHeld/ESC_HOLD), 6, MAROON);
        }

        EndMode2D();
        EndDrawing();
    }

    CommonUnload();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
