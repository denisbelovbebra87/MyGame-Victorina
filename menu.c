#include "scenes.h"
#include "ui.h"

Scene MenuScene(void)
{
    Scene next = SCENE_MENU;

    DrawText("MY GAME", 300, 80, 40, BLACK);
    if (Button((Rectangle){ 300, 170, 200, 50 }, "Play"))     { GameReset(); next = SCENE_GAME; }
    if (Button((Rectangle){ 300, 235, 200, 50 }, "Settings")) next = SCENE_SETTINGS;
    if (Button((Rectangle){ 300, 300, 200, 50 }, "Exit"))     { ExitStart(SCENE_MENU); next = SCENE_EXIT; }

    return next;
}
