// «Прощание»: выйти можно, но не сразу. Аварийный выход — держать Esc (см. main.c)
#include "scenes.h"
#include "ui.h"
#include "common.h"

static Scene back;
static int step;
static int dodges;
static float timer;
static Rectangle yes;

void ExitStart(Scene from)
{
    back = from;
    step = 0;
    dodges = 0;
    timer = 0;
    yes = (Rectangle){ 220, 260, 150, 46 };
}

Scene ExitScene(void)
{
    Scene next = SCENE_EXIT;
    char buf[200];
    ClearBackground(RAYWHITE);

    if (step == 0)                       // кнопка «Да» убегает
    {
        TextCenter("Точно выйти?", 400, 140, 30, BLACK);
        if (dodges < 5 && CheckCollisionPointRec(GetMousePosition(), yes))
        {
            dodges++;
            yes.x = (float)GetRandomValue(20, 630);
            yes.y = (float)GetRandomValue(200, 390);
            Play(SND_MOVE, 1.0f + dodges*0.1f);
        }
        if (Button(yes, "Да")) step = 1;
        else if (Button((Rectangle){ 430, 260, 150, 46 }, "Нет")) next = back;
    }
    else if (step == 1)                  // давим на жалость
    {
        Subst("{name}, а как же последствия?", buf, sizeof buf);
        TextCenter(buf, 400, 140, 28, BLACK);
        if (Button((Rectangle){ 250, 220, 300, 80 }, "Остаться")) next = back;
        if (Button((Rectangle){ 340, 360, 120, 20 }, "всё равно выйти")) step = 2;
    }
    else if (step == 2)                  // настоящая кнопка выхода называется иначе
    {
        TextCenter("Нажми ту, где НЕ написано «Выйти»", 400, 120, 24, BLACK);
        if (Button((Rectangle){ 120, 220, 160, 50 }, "Выйти"))  { step = 0; dodges = 0; }
        if (Button((Rectangle){ 320, 220, 160, 50 }, "Остаться")) step = 3;
        if (Button((Rectangle){ 520, 220, 160, 50 }, "ВЫЙТИ"))  { step = 0; dodges = 0; }
        TextCenter("(да, именно ту)", 400, 300, 14, LIGHTGRAY);
    }
    else
    {
        ClearBackground(BLACK);
        Subst("Ладно. До встречи, {name}.", buf, sizeof buf);
        TextCenter(buf, 400, 210, 26, RAYWHITE);
        timer += GetFrameTime();
        if (timer > 2.0f) next = SCENE_QUIT;
    }
    return next;
}
