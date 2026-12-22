#ifndef SCENES_H
#define SCENES_H

#include "raylib.h"

typedef enum { SCENE_MENU, SCENE_GAME, SCENE_SETTINGS, SCENE_EXIT, SCENE_QUIT } Scene;

// Каждая сцена рисует себя и возвращает, какая сцена будет следующей
// (если остаёмся в этой же сцене, возвращаем её саму).
Scene MenuScene(void);
Scene GameScene(void);
Scene SettingsScene(void);
Scene ExitScene(void);

void GameReset(void);          // начать игру заново
void ExitStart(Scene from);    // начать «прощание», from: куда вернуться, если передумают

#endif
