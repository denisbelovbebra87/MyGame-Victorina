// Параметры: всё выглядит полезным, ничего не помогает
#include <math.h>
#include "scenes.h"
#include "ui.h"
#include "common.h"

static float volume = 0.3f;     // положение ползунка (работает наоборот)
static float darkness = 0.0f;   // «яркость» только затемняет
static bool  trustBox = true;
static float trustTimer;
static int   skipDodges;
static float skipX = 80;
static int   dontPress;
static float blackTimer;
static const char *note = "";

static void Poke(const char *msg)
{
    settingsPokes++;
    note = msg;
}

Scene SettingsScene(void)
{
    Scene next = SCENE_SETTINGS;
    float dt = GetFrameTime();
    Vector2 m = GetMousePosition();
    char buf[256];

    if (blackTimer > 0)                       // наказание за «не нажимать»
    {
        blackTimer -= dt;
        ClearBackground(BLACK);
        Subst("Компьютер {pc}. Время {time}. Просили же.", buf, sizeof buf);
        TextCenter(buf, 400, 210, 20, RAYWHITE);
        return next;
    }

    TextCenter("ПАРАМЕТРЫ", 400, 24, 30, BLACK);

    // громкость: чем правее, тем тише
    TextFit("Громкость", 80, 86, 20, 235, BLACK);
    Rectangle bar = { 330, 92, 300, 8 };
    DrawRectangleRec(bar, LIGHTGRAY);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, (Rectangle){ 320, 80, 320, 32 }))
    {
        volume = fminf(fmaxf((m.x - bar.x)/bar.width, 0), 1);
        SetMasterVolume(1.0f - 0.85f*volume);
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, (Rectangle){ 320, 80, 320, 32 }))
    {
        Poke("Громче — это тише. Всё честно.");
        Play(SND_OK, 1.0f);
    }
    DrawCircle((int)(bar.x + volume*bar.width), 96, 10, DARKGRAY);

    TextFit("Яркость", 80, 134, 20, 235, BLACK);
    if (Button((Rectangle){ 330, 128, 140, 34 }, "Прибавить"))
    {
        darkness = fminf(darkness + 0.2f, 0.6f);
        Poke("Яркость прибавлена. Глаза привыкнут.");
    }

    TextFit("Доверять рассказчику", 80, 182, 20, 235, BLACK);
    if (Button((Rectangle){ 330, 176, 140, 34 }, trustBox ? "ВКЛ" : "ВЫКЛ"))
    {
        trustBox = false;
        trustTimer = 1.4f;
        Poke("Выключено.");
    }
    if (!trustBox && (trustTimer -= dt) <= 0)
    {
        trustBox = true;
        note = "Включено обратно. Так спокойнее.";
    }

    // кнопка убегает от курсора, на пятый раз поддаётся
    Rectangle skip = { skipX, 230, 220, 34 };
    if (skipDodges < 4 && CheckCollisionPointRec(m, skip))
    {
        skipDodges++;
        skipX = (skipX < 300) ? 520 : (skipX > 400 ? 300 : 80);
        skip.x = skipX;
        Play(SND_MOVE, 1.4f);
    }
    if (Button(skip, "Пропустить всё")) Poke("Пропустить нельзя. Каждый выбор имеет последствие.");

    if (Button((Rectangle){ 80, 282, 220, 34 }, "НЕ НАЖИМАТЬ"))
    {
        dontPress++;
        if (dontPress == 1)      Poke("Ну вот.");
        else if (dontPress == 2) Poke(TextFormat("Экран %d на %d. Надпись видно отлично.",
                                                 GetMonitorWidth(GetCurrentMonitor()), GetMonitorHeight(GetCurrentMonitor())));
        else if (dontPress == 3) Poke(TextFormat("%s. Пожалуйста.", PlayerName()));
        else if (dontPress == 4) Poke("Последнее предупреждение.");
        else { blackTimer = 3.0f; dontPress = 0; Play(SND_BREAK, 0.6f); Poke(""); }
    }

    if (Button((Rectangle){ 330, 282, 220, 34 }, "Очистить память"))
        Poke(TextFormat("Память очищена. Это был твой запуск номер %d. Ой.", launches));

    // подсказка внизу
    char rows[3][256];
    int n = WrapInto(rows, 3, note, 640, 18);
    for (int i = 0; i < n; i++) TextCenter(rows[i], 400, 326 + i*20.0f, 18, MAROON);

    if (Button((Rectangle){ 300, 394, 200, 40 }, "Назад"))
    {
        darkness = 0;            // затемнение не уносим с собой
        note = "";
        next = SCENE_MENU;
    }

    DrawRectangle(0, 0, 800, 450, Fade(BLACK, darkness));
    return next;
}
