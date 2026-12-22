// Две концовки: могила (если верили) и кома (если не верили)
#include <math.h>
#include <string.h>
#include "raylib.h"
#include "common.h"
#include "endings.h"

typedef enum { V_VOID, V_DIZZY, V_ROOM, V_GLITCHROOM, V_FAKEMENU, V_GRAVE, V_WARD } View;
typedef struct Step { View view; float time; const char *text; } Step;   // time = 0: ждём Enter

static const Step graveEnding[] = {
    { V_VOID,       4.5f, "Спасибо. Правда. С тобой легко." },
    { V_VOID,       4.5f, "Поэтому скажу как есть: всё это было ложью." },
    { V_DIZZY,      4.5f, "Нет никакого Деклана. Нет статьи. Нет института." },
    { V_DIZZY,      5.0f, "Кружится голова?.. Это пройдёт. Всё пройдёт." },
    { V_VOID,       2.0f, "" },
    { V_ROOM,       5.0f, "Будильник. Потолок. {time}. Просто сон, {name}." },
    { V_GLITCHROOM, 2.5f, "Просто сон. Просто сон. Просто с" },
    { V_VOID,       3.0f, "" },
    { V_GRAVE,      0,    "" },
};

static const Step comaEnding[] = {
    { V_VOID,       4.0f, "Не веришь. И правильно." },
    { V_VOID,       4.5f, "Всё это обманка. Просыпайся." },
    { V_DIZZY,      2.5f, "Просыпайся." },
    { V_ROOM,       5.0f, "{time}. Своя комната. Фух. Дома." },
    { V_GLITCHROOM, 3.0f, "Только окна тут раньше не было." },
    { V_VOID,       2.0f, "Это тоже обманка." },
    { V_FAKEMENU,   4.0f, "" },
    { V_GLITCHROOM, 2.0f, "Просыпайся. {name}. ПРОСЫПАЙСЯ." },
    { V_VOID,       2.5f, "" },
    { V_WARD,       5.0f, "...пульс есть. Открываются глаза!" },
    { V_WARD,       5.5f, "{name}? Всё хорошо. Это была кома." },
    { V_WARD,       6.0f, "Всё это время вслух читали одну статью. Чтобы было за что держаться." },
    { V_WARD,       0,    "На тумбочке распечатка: «Каждый выбор — имеет последствие»." },
};

static const Step *steps;
static int count, cur, lastLetters;
static float t, beat;
static RenderTexture2D canvas;

void EndingStart(bool believed)
{
    steps = believed ? graveEnding : comaEnding;
    count = believed ? (int)(sizeof graveEnding/sizeof *steps) : (int)(sizeof comaEnding/sizeof *steps);
    cur = 0; t = 0; beat = 0; lastLetters = 0;
    if (canvas.id == 0) canvas = LoadRenderTexture(1920, 1080);
    SaveEnding(believed ? END_GRAVE : END_COMA);
}

static void Room(bool broken)
{
    ClearBackground((Color){ 214, 200, 180, 255 });
    DrawRectangle(0, 320, 800, 130, (Color){ 130, 95, 70, 255 });
    DrawRectangle(520, 60, 180, 140, broken ? BLACK : (Color){ 160, 210, 255, 255 });
    DrawRectangleLines(520, 60, 180, 140, DARKBROWN);
    DrawLine(610, 60, 610, 200, DARKBROWN);
    DrawRectangle(70, 250, 330, 90, (Color){ 90, 110, 160, 255 });
    DrawRectangle(85, 232, 90, 40, RAYWHITE);
    DrawRectangle(440, 260, 90, 80, DARKBROWN);
    DrawRectangle(455, 232, 60, 28, BLACK);
    TextCenter(broken ? "??:??" : "07:00", 485, 238, 16, RED);
    if (broken)
        for (int i = 0; i < 14; i++)
            DrawRectangle(GetRandomValue(0, 750), GetRandomValue(0, 440), GetRandomValue(20, 200),
                          GetRandomValue(2, 12), Fade(GetRandomValue(0, 1) ? BLACK : SKYBLUE, 0.7f));
}

static void Grave(void)
{
    char buf[128];
    ClearBackground((Color){ 8, 10, 20, 255 });
    DrawCircle(660, 80, 36, (Color){ 220, 220, 200, 255 });
    DrawRectangle(0, 370, 800, 80, (Color){ 20, 35, 25, 255 });
    DrawCircle(400, 150, 130, GRAY);
    DrawRectangle(270, 150, 260, 225, GRAY);
    TextCenter(PlayerName(), 400, 80, strlen(PlayerName()) > 12 ? 22 : 34, BLACK);
    Subst("? — {date}", buf, sizeof buf);
    TextCenter(buf, 400, 140, 22, BLACK);
    TextCenter("«Верю»", 400, 200, 30, BLACK);
    TextCenter(TextFormat("доверие: %d%%", TrustPercent()), 400, 260, 20, DARKGRAY);
    TextCenter("Enter", 400, 420, 14, GRAY);
}

static void Ward(float dt)
{
    ClearBackground((Color){ 228, 238, 240, 255 });
    DrawRectangle(60, 270, 420, 90, WHITE);
    DrawRectangle(80, 250, 100, 40, (Color){ 210, 220, 230, 255 });
    DrawRectangle(60, 360, 14, 60, GRAY);
    DrawRectangle(466, 360, 14, 60, GRAY);
    DrawRectangle(520, 80, 220, 140, (Color){ 10, 30, 20, 255 });
    // кардиограмма бежит по монитору
    float now = (float)GetTime();
    for (int x = 0; x < 200; x += 2)
    {
        float p0 = fmodf(now*90 + x, 100), p1 = fmodf(now*90 + x + 2, 100);
        float y0 = 150 - ((p0 > 40 && p0 < 52) ? sinf((p0 - 40)/12*6.283f)*45 : 0);
        float y1 = 150 - ((p1 > 40 && p1 < 52) ? sinf((p1 - 40)/12*6.283f)*45 : 0);
        DrawLineEx((Vector2){ 530.0f + x, y0 }, (Vector2){ 532.0f + x, y1 }, 2, GREEN);
    }
    DrawRectangle(560, 270, 90, 90, BROWN);
    DrawRectangle(575, 262, 55, 14, WHITE);
    beat += dt;
    if (beat > 1.1f) { beat = 0; Play(SND_BEAT, 2.0f); }
}

Scene EndingFrame(float dt)
{
    const Step *s = &steps[cur];
    t += dt;

    char full[256];
    Subst(s->text, full, sizeof full);
    int total = GetCodepointCount(full);
    int letters = (int)(t*TYPE_SPEED);
    if (letters > total) letters = total;
    if (letters/2 != lastLetters/2) Play(SND_TEXT, 0.9f);
    lastLetters = letters;

    switch (s->view)
    {
        case V_ROOM:       Room(false); break;
        case V_GLITCHROOM: Room(true);  break;
        case V_GRAVE:      Grave();     break;
        case V_WARD:       Ward(dt);    break;
        case V_FAKEMENU:
            ClearBackground(RAYWHITE);
            DrawText("MY GAME", 300, 80, 40, BLACK);
            for (int i = 0; i < 3; i++)
            {
                bool pressed = (i == 0 && t > 2);
                DrawRectangle(300, 170 + i*65, 200, 50, pressed ? DARKGRAY : LIGHTGRAY);
                TextCenter(i == 0 ? "Play" : (i == 1 ? "Settings" : "Exit"), 400, 184.0f + i*65, 22, pressed ? RAYWHITE : BLACK);
            }
            DrawCircle(t < 2 ? (int)(620 - t*105) : 410, t < 2 ? (int)(400 - t*102) : 196, 6, BLACK);  // курсор сам
            break;
        default: ClearBackground(BLACK); break;
    }

    // головокружение: перерисовываем экран с покачиванием
    if (s->view == V_DIZZY)
    {
        BeginTextureMode(canvas);
        ClearBackground(BLACK);
        BeginMode2D((Camera2D){ .zoom = 2.4f });
        char rows[3][256];
        int n = WrapInto(rows, 3, full, 620, 26);
        int left = letters;
        for (int i = 0; i < n; i++)
        {
            int c = GetCodepointCount(rows[i]), k = left < c ? left : c;
            left -= k;
            TextCenter(TextSubtext(rows[i], 0, Utf8Bytes(rows[i], k)), 400, 190.0f + i*34, 26, WHITE);
        }
        EndMode2D();
        EndTextureMode();
        BeginMode2D(gView);
        ClearBackground(BLACK);
        float now = (float)GetTime();
        for (int i = 2; i >= 0; i--)
        {
            float a = sinf(now*1.7f - i*0.5f)*9.0f;
            float z = 1.0f + 0.07f*sinf(now*2.3f - i*0.4f);
            DrawTexturePro(canvas.texture, (Rectangle){ 0, 0, 1920, -1080 },
                           (Rectangle){ 400, 225, 800*z, 450*z }, (Vector2){ 400*z, 225*z }, a,
                           Fade(WHITE, i ? 0.35f : 1.0f));
        }
    }
    else if (total > 0)
    {
        char rows[3][256];
        int n = WrapInto(rows, 3, full, 700, 22);
        float y = (s->view == V_VOID) ? 200.0f : 375.0f;
        if (s->view != V_VOID) DrawRectangle(30, 365, 740, 20 + n*28, Fade(BLACK, 0.85f));
        int left = letters;
        for (int i = 0; i < n; i++)
        {
            int c = GetCodepointCount(rows[i]), k = left < c ? left : c;
            left -= k;
            TextCenter(TextSubtext(rows[i], 0, Utf8Bytes(rows[i], k)), 400, y + i*28, 22, WHITE);
        }
    }

    bool skip = IsKeyPressed(KEY_ENTER) && letters >= total && t > 0.8f;
    if ((s->time > 0 && t >= s->time) || skip)
    {
        if (cur == count - 1) return SCENE_MENU;
        cur++; t = 0; lastLetters = 0;
    }
    return SCENE_GAME;
}
