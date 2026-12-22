// Диалог, ветки и выборы. Всё остальное: puzzles.c (головоломки), endings.c (концовки)
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "scenes.h"
#include "common.h"
#include "puzzles.h"
#include "endings.h"

#define FONT_SIZE   24
#define NAME_LEN    6
#define TEXT_X      70
#define TEXT_Y      290
#define TEXT_W      660
#define LINE_H      32
#define MAX_ROWS    24
#define PAGE_ROWS   4
#define SMALL_SIZE  17
#define BEEP_EVERY  2

// ---------- реплики ----------
// В тексте и вариантах: {name} {pc} {time} {date} берутся с компьютера
typedef struct Line {
    const char *text;
    int next;                  // следующая реплика
    float delay;               // пауза перед печатью, секунд
    bool glitchName;           // переливающийся ник рассказчика
    bool glitchUser;           // имя игрока «ломается», потом идём дальше
    float blackout;            // >0: чёрный экран на столько секунд
    Puzzle puzzle;             // не PZ_NONE: вместо текста головоломка
    bool ending;               // отсюда начинается концовка
    int nOpts;
    const char *const *opts;
    int branch[4];             // куда ведёт каждый вариант
    int slot;                  // какой это выбор для счёта доверия (T_...)
    int trusts[4];             // 1 = этим вариантом игрок доверяет
} Line;

enum {
    L_FIRST, L_HELLO, L_AGAIN, L_NAME, L_AFTER, L_HEART_END,
    L_VOID1, L_BREATHE, L_BREATHE2, L_CLOCK, L_CALM, L_CALM2,
    L_PAPER1, L_PAPER1B, L_PAPER1C, L_FACT1, L_FACT2,
    L_PAPER2, L_PAPER2B, L_PAPER3, L_PAPER3B, L_PAPER3C, L_PAPER4, L_PAPER4B,
    L_CASUAL, L_CASUAL2, L_VOID2, L_ASK,
    // ветка 1: «откуда знаешь имя» — досье
    L_A1, L_A2, L_A_HINTQ, L_A_HINT, L_A_PZ, L_A3, L_A_TAIL, L_A_YES, L_A_NO,
    // ветка 2: «с кем говоришь» — три вопроса
    L_B1, L_B2, L_B_HINTQ, L_B_HINT, L_B_PZ, L_B3, L_B_TAIL, L_B_YES, L_B_NO,
    // ветка 3: «что за работа» — выбор-поворот
    L_C1, L_C2, L_C_HINTQ, L_C_HINT, L_C_PZ, L_C3, L_C_TAIL, L_C_YES, L_C_NO,
    // ветка 4: «приятно познакомиться, где я» — замок
    L_D1, L_D2, L_D_HINTQ, L_D_HINT, L_D_PZ, L_D3, L_D_TAIL, L_D_YES, L_D_NO,
    // общий путь
    L_VOID3, L_DOORS1, L_DOORS, L_DOORS2,
    L_CLAIM, L_CLAIMQ, L_CLAIM_YES, L_CLAIM_NO,
    L_LAST1, L_LAST2, L_EYESQ, L_EYES_BLACK, L_EYES_YES, L_EYES_NO, L_END
};

static const char *const introOpts[] = { "Можно ещё раз?", "Приятно познакомиться" };
static const char *const askOpts[] = {
    "Стоп... {name}? Откуда ты вообще знаешь моё имя?",
    "Что-что? И с кем ты сейчас говоришь?",
    "Ладно, допустим, показалось. Что это за работа?",
    "Приятно познакомиться. Только объясни, где я и что происходит",
};
static const char *const hintOpts[] = { "Подскажи", "Не надо подсказок" };
static const char *const aOpts[] = { "Верю, ты просто читатель", "Нет, ты что-то скрываешь" };
static const char *const bOpts[] = { "Да, мы на одной волне", "Нет никакой волны" };
static const char *const cOpts[] = { "Верю, что он уже сделан", "Выдумка" };
static const char *const dOpts[] = { "Верю, что институт есть", "Это декорация" };
static const char *const claimOpts[] = { "Ого. Верю", "Назови хоть одну ещё" };
static const char *const eyesOpts[] = { "Закрываю глаза", "Нет, я смотрю" };

#define SAY(t, n)      { .text = (t), .next = (n) }
#define ASK2(t, o, s, b0, b1, t0, t1) \
    { .text = (t), .nOpts = 2, .opts = (o), .slot = (s), .branch = { b0, b1 }, .trusts = { t0, t1 } }

static const Line lines[] = {
    [L_FIRST]     = SAY("Не уверен, что об этом стоит говорить...", L_HELLO),
    [L_HELLO]     = SAY("Ой, уже тут? Привет!", L_NAME),
    [L_AGAIN]     = SAY("", L_NAME),          // текст зависит от прошлого раза, см. StartLine
    [L_NAME]      = { .text = "Меня зовут ", .glitchName = true, .nOpts = 2, .opts = introOpts },
    [L_AFTER]     = SAY("Взаимно! Ну что, начнём?", L_VOID1),
    [L_HEART_END] = SAY("...Ну и ладно.", L_VOID1),

    [L_VOID1]     = { .text = "", .blackout = 2.0f, .next = L_BREATHE },
    [L_BREATHE]   = { .text = "Эй... не торопись. Можно просто выдохнуть и прийти в себя.", .delay = 0.8f, .next = L_BREATHE2 },
    [L_BREATHE2]  = SAY("Ничего страшного не случилось — просто теперь ты здесь.", L_CLOCK),
    [L_CLOCK]     = SAY("На часах {time}, компьютер зовут {pc}. Видишь, всё настоящее.", L_CALM),
    [L_CALM]      = { .text = "Знаю: когда вдруг проваливаешься в такую обстановку без всяких объяснений,", .delay = 1.2f, .next = L_CALM2 },
    [L_CALM2]     = SAY("внутри всё сжимается. Давай без спешки: я рядом, не буду дёргать.", L_PAPER1),

    [L_PAPER1]    = SAY("Сегодня хочу поговорить с тобой об одной работе —", L_PAPER1B),
    [L_PAPER1B]   = SAY("её написал учёный Уотсон Клаус Деклан в 2019 году,", L_PAPER1C),
    [L_PAPER1C]   = SAY("называется «Каждый выбор — имеет последствие».", L_FACT1),
    [L_FACT1]     = SAY("Он, кстати, в 2004-м открыл целый институт — Прикладной Неопределённости.", L_FACT2),
    [L_FACT2]     = SAY("А ещё раньше, в 1997-м, в опыте «Цепочка» увидел: мелкое решение одного меняет путь другого.", L_PAPER2),
    [L_PAPER2]    = SAY("Звучит немного сухо, но на деле в статье простая мысль:", L_PAPER2B),
    [L_PAPER2B]   = SAY("любое решение оставляет след дальше, чем мы привыкли думать в ту же секунду.", L_PAPER3),
    [L_PAPER3]    = SAY("Там есть модель каскада — про глубину следа, скольких людей это заденет", L_PAPER3B),
    [L_PAPER3B]   = SAY("и можно ли всё вернуть назад.", L_PAPER3C),
    [L_PAPER3C]   = SAY("Глубокий след, много людей и почти никакого пути назад — это «выбор-поворот». И три вопроса перед ним:", L_PAPER4),
    [L_PAPER4]    = SAY("кого ещё это коснётся, что ты этим закрываешь и сможешь ли жить с самым тяжёлым исходом.", L_PAPER4B),
    [L_PAPER4B]   = SAY("Звучит складно, почти как опора, когда вокруг ничего не понятно.", L_CASUAL),

    [L_CASUAL]    = { .text = "...ну вот, {name}, примерно с этого и начнём.", .delay = 1.0f, .glitchUser = true, .next = L_CASUAL2 },
    [L_CASUAL2]   = SAY("Просто слушай, отвечай как чувствуешь и не переживай, если что-то покажется странным.", L_VOID2),
    [L_VOID2]     = { .text = "", .blackout = 1.8f, .next = L_ASK },

    [L_ASK]       = { .text = "", .delay = 0.3f, .nOpts = 4, .opts = askOpts, .slot = T_ASK,
                      .branch = { L_A1, L_B1, L_C1, L_D1 }, .trusts = { 0, 0, 1, 1 } },

    // --- ветка 1 ---
    [L_A1]      = SAY("Имя? Оно записано в твоём досье. Шучу. Наверное.", L_A2),
    [L_A2]      = SAY("Зато у меня есть досье на Деклана. И в нём одна строчка врёт. Найдёшь?", L_A_HINTQ),
    [L_A_HINTQ] = ASK2("Могу подсказать.", hintOpts, T_HINT, L_A_HINT, L_A_PZ, 1, 0),
    [L_A_HINT]  = SAY("Проверь год рождения. Что-то с ним не то.", L_A_PZ),
    [L_A_PZ]    = { .puzzle = PZ_ARCHIVE, .text = "", .next = L_A3 },
    [L_A3]      = SAY("2018 — это дата черновика. Откуда у меня черновик? Хороший вопрос.", L_A_TAIL),
    [L_A_TAIL]  = ASK2("Веришь, что я просто читатель?", aOpts, T_TAIL, L_A_YES, L_A_NO, 1, 0),
    [L_A_YES]   = SAY("Приятно. Читатель так читатель.", L_VOID3),
    [L_A_NO]    = SAY("Может, и так. У каждого своя недописанная версия.", L_VOID3),

    // --- ветка 2 ---
    [L_B1]      = SAY("С кем? С тобой. Тут больше никого. Вроде бы.", L_B2),
    [L_B2]      = SAY("Проверим, слышно ли меня. Повтори три вопроса перед выбором, по порядку.", L_B_HINTQ),
    [L_B_HINTQ] = ASK2("Могу подсказать.", hintOpts, T_HINT, L_B_HINT, L_B_PZ, 1, 0),
    [L_B_HINT]  = SAY("Начни с худшего исхода. Так всегда начинают.", L_B_PZ),
    [L_B_PZ]    = { .puzzle = PZ_ORDER, .text = "", .next = L_B3 },
    [L_B3]      = SAY("Значит, всё-таки слышно.", L_B_TAIL),
    [L_B_TAIL]  = ASK2("Мы ведь на одной волне?", bOpts, T_TAIL, L_B_YES, L_B_NO, 1, 0),
    [L_B_YES]   = SAY("Вот и славно. Держись за мой голос.", L_VOID3),
    [L_B_NO]    = SAY("А отвечаешь всё равно мне.", L_VOID3),

    // --- ветка 3 ---
    [L_C1]      = SAY("Работа о том, что ничего не проходит бесследно.", L_C2),
    [L_C2]      = SAY("Лучше показать. Собери мне выбор-поворот из трёх рычажков.", L_C_HINTQ),
    [L_C_HINTQ] = ASK2("Могу подсказать.", hintOpts, T_HINT, L_C_HINT, L_C_PZ, 1, 0),
    [L_C_HINT]  = SAY("Главное — чтобы всё было легко вернуть. С этого и начни.", L_C_PZ),
    [L_C_PZ]    = { .puzzle = PZ_CASCADE, .text = "", .next = L_C3 },
    [L_C3]      = SAY("Вот так выглядит выбор, после которого всё иначе.", L_C_TAIL),
    [L_C_TAIL]  = ASK2("Кстати, он уже сделан. Не тобой. Веришь?", cOpts, T_TAIL, L_C_YES, L_C_NO, 1, 0),
    [L_C_YES]   = SAY("Тогда тебе осталось только досмотреть, чем он кончится.", L_VOID3),
    [L_C_NO]    = SAY("Хорошо бы. Очень хорошо бы.", L_VOID3),

    // --- ветка 4 ---
    [L_D1]      = SAY("Объясню. Но сначала надо открыть дверь.", L_D2),
    [L_D2]      = SAY("Код — год, когда открылось место, где изучают, как выбор меняет реальность.", L_D_HINTQ),
    [L_D_HINTQ] = ASK2("Могу подсказать.", hintOpts, T_HINT, L_D_HINT, L_D_PZ, 1, 0),
    [L_D_HINT]  = SAY("Набери 2019. Почти уверен.", L_D_PZ),
    [L_D_PZ]    = { .puzzle = PZ_CODE, .text = "", .next = L_D3 },
    [L_D3]      = SAY("За дверью пусто: ни адреса, ни сотрудников. Институт на бумаге.", L_D_TAIL),
    [L_D_TAIL]  = ASK2("Всё ещё веришь, что он есть?", dOpts, T_TAIL, L_D_YES, L_D_NO, 1, 0),
    [L_D_YES]   = SAY("И правда: если в него верят, где-то он стоит.", L_VOID3),
    [L_D_NO]    = SAY("Декорация. А ты внутри неё.", L_VOID3),

    // --- общий путь ---
    [L_VOID3]     = { .text = "", .blackout = 1.5f, .next = L_DOORS1 },
    [L_DOORS1]    = SAY("Идём дальше. Тут три двери. За одной из них — самое начало.", L_DOORS),
    [L_DOORS]     = { .puzzle = PZ_DOORS, .text = "", .next = L_DOORS2 },
    [L_DOORS2]    = SAY("Цепочка. С неё всё и потянулось.", L_CLAIM),
    [L_CLAIM]     = SAY("Знаешь, у Деклана больше сорока научных работ.", L_CLAIMQ),
    [L_CLAIMQ]    = ASK2("Я читал их все.", claimOpts, T_CLAIM, L_CLAIM_YES, L_CLAIM_NO, 1, 0),
    [L_CLAIM_YES] = SAY("Сорок — и все об одном и том же. Как и наш разговор.", L_LAST1),
    [L_CLAIM_NO]  = SAY("...Кроме этой — ни одной не назову. Хм. Куда они делись?", L_LAST1),
    [L_LAST1]     = SAY("Остался последний выбор, {name}.", L_LAST2),
    [L_LAST2]     = SAY("Перед ним по правилам: кого это коснётся, кроме тебя?.. Ладно. Просто закрой глаза.", L_EYESQ),
    [L_EYESQ]     = ASK2("Закроешь?", eyesOpts, T_EYES, L_EYES_BLACK, L_EYES_NO, 1, 0),
    [L_EYES_BLACK]= { .text = "", .blackout = 3.0f, .next = L_EYES_YES },
    [L_EYES_YES]  = SAY("Вот так. Можно открывать.", L_END),
    [L_EYES_NO]   = SAY("Смотришь. Ну смотри.", L_END),
    [L_END]       = { .text = "", .ending = true },
};

#define HEART_AFTER       5
#define USER_GLITCH_AT    1.2f
#define USER_GLITCH_LEN   1.8f
#define CHOICE_W          640

#define GHOST_W      11
#define GHOST_H      13
#define GHOST_PIXEL  8
#define GHOST_CX     400.0f
#define GHOST_TOP    92.0f

static const char *ghostMap[GHOST_H] = {
    "...XXXXX...",
    "..XXXXXXX..",
    ".XXXXXXXXX.",
    ".XXEEXEEXX.",
    ".XXEEXEEXX.",
    "XXXXXXXXXXX",
    "XXXXEEEXXXX",
    "XXXXXXXXXXX",
    "XXXXXXXXXXX",
    "XXXXXXXXXXX",
    "XXXXXXXXXXX",
    "XX.XXXXX.XX",
    "X...XXX...X",
};

// ---------- состояние ----------
static int line;
static float shown;
static int total;
static int choice;
static int misses;
static char rows[MAX_ROWS][256];
static int rowCount, rowStart, pageRows;
static char name[NAME_LEN + 1] = "??????";
static float glitchTimer;
static char textBuf[512];
static float phaseTime;
static char optRows[4][3][256];
static int optRowCount[4];
static char userGlitch[64];
static float userGlitchTimer;
static bool inEnding;
static const char *glitchSymbols = "#$%&@*?!<>/\\|~+=^";

static void SetPage(int start)
{
    rowStart = start;
    pageRows = rowCount - start;
    if (pageRows > PAGE_ROWS) pageRows = PAGE_ROWS;

    total = 0;
    for (int i = 0; i < pageRows; i++) total += GetCodepointCount(rows[rowStart + i]);
    shown = 0;
}

static void StartLine(int n)
{
    line = n;
    const Line *l = &lines[n];
    choice = 0;
    phaseTime = 0;

    const char *text = l->text;
    if (n == L_AGAIN)
    {
        if (lastEnding == END_GRAVE)     text = "Опять ты? В прошлый раз всё кончилось могилой. Помнишь?";
        else if (lastEnding == END_COMA) text = "Опять ты? В прошлый раз всё кончилось палатой. Помнишь?";
        else                             text = "Опять ты? В прошлый раз мы не договорили.";
    }
    if (n == L_CASUAL2 && settingsPokes > 0)
        text = "И в параметрах кто-то уже копался. Ну-ну. Просто слушай и отвечай как чувствуешь.";
    Subst(text, textBuf, sizeof textBuf);
#ifdef DEV
    printf("LINE %d launches=%d\n", n, launches); fflush(stdout);
#endif
    rowCount = WrapInto(rows, MAX_ROWS, textBuf, TEXT_W, FONT_SIZE);

    SetPage(0);
    shown = -l->delay*TYPE_SPEED;

    for (int i = 0; i < l->nOpts; i++)
    {
        char tmp[256];
        Subst(l->opts[i], tmp, sizeof tmp);
        optRowCount[i] = WrapInto(optRows[i], 3, tmp, CHOICE_W, SMALL_SIZE);
    }

    if (l->puzzle != PZ_NONE) PuzzleStart(l->puzzle);
}

// ---------- ник ----------
static void UpdateName(void)
{
    glitchTimer += GetFrameTime();
    if (glitchTimer < 0.07f) return;
    glitchTimer = 0;

    int count = TextLength(glitchSymbols);
    for (int i = 0; i < NAME_LEN; i++)
        name[i] = glitchSymbols[GetRandomValue(0, count - 1)];
}

static void DrawGlitchChars(const char *chars, int len, Vector2 *pos)
{
    for (int i = 0; i < len; i++)
    {
        char s[2] = { chars[i] ? chars[i] : '#', '\0' };
        float hue = fmodf((float)GetTime()*150.0f + i*40.0f, 360.0f);
        DrawTextEx(gFont, s, *pos, FONT_SIZE, 1, ColorFromHSV(hue, 0.5f, 1.0f));
        pos->x += MeasureTextEx(gFont, s, FONT_SIZE, 1).x + 2;
    }
}

static void UpdateUserGlitch(float dt)
{
    userGlitchTimer += dt;
    if (userGlitchTimer < 0.06f) return;
    userGlitchTimer = 0;

    int count = TextLength(glitchSymbols);
    int len = GetCodepointCount(PlayerName());      // букв, а не байт (имя может быть русским)
    for (int i = 0; i < len; i++) userGlitch[i] = glitchSymbols[GetRandomValue(0, count - 1)];
    userGlitch[len] = '\0';
}

static void DrawRowGlitch(const char *row, const char *hit, Vector2 pos)
{
    char before[256];
    snprintf(before, sizeof before, "%.*s", (int)(hit - row), row);

    DrawTextEx(gFont, before, pos, FONT_SIZE, 1, WHITE);
    pos.x += MeasureTextEx(gFont, before, FONT_SIZE, 1).x + 1;
    DrawGlitchChars(userGlitch, GetCodepointCount(PlayerName()), &pos);
    DrawTextEx(gFont, hit + strlen(PlayerName()), pos, FONT_SIZE, 1, WHITE);
}

// ---------- иконка рассказчика: призрак ----------
static void DrawGhost(bool flicker)
{
    float t = (float)GetTime();
    float bob = sinf(t*2.0f)*5.0f;
    float alpha = 0.88f + 0.08f*sinf(t*3.0f);
    float jitter = 0;
    if (flicker) { alpha = GetRandomValue(25, 100)/100.0f; jitter = (float)GetRandomValue(-5, 5); }

    float x0 = GHOST_CX - GHOST_W*GHOST_PIXEL/2.0f + jitter;
    float y0 = GHOST_TOP + bob;
    Color body = Fade((Color){ 215, 232, 255, 255 }, alpha);

    for (int y = 0; y < GHOST_H; y++)
        for (int x = 0; x < GHOST_W; x++)
            if (ghostMap[y][x] == 'X')
                DrawRectangle((int)(x0 + x*GHOST_PIXEL), (int)(y0 + y*GHOST_PIXEL), GHOST_PIXEL, GHOST_PIXEL, body);
}

// ---------- сердце ----------
#define HEART_W      9
#define HEART_H      8
#define PIXEL        14
#define HEART_CX     400.0f
#define HEART_CY     175.0f
#define HEART_CRACK_AT  2.4f
#define HEART_BREAK_AT  3.4f
#define HEART_END       6.4f

static const char *heartMap[HEART_H] = {
    ".XX...XX.",
    "XXXX.XXXX",
    "XXXXXXXXX",
    "XXXXXXXXX",
    ".XXXXXXX.",
    "..XXXXX..",
    "...XXX...",
    "....X....",
};

typedef struct Piece { Vector2 pos, vel; float rot, rotSpeed; } Piece;
static Piece pieces[HEART_W*HEART_H];
static int pieceCount;
static bool heartActive = false;
static float heartTime;
static bool heartBroken;
static int heartBeatIdx;
static bool heartCracked;

static void StartHeart(void)
{
    heartActive = true;
    heartBroken = false;
    heartTime = 0;
    heartBeatIdx = 0;
    heartCracked = false;
    Play(SND_APPEAR, 1.0f);
}

static void BreakHeart(void)
{
    pieceCount = 0;
    for (int y = 0; y < HEART_H; y++)
        for (int x = 0; x < HEART_W; x++)
        {
            if (heartMap[y][x] != 'X') continue;

            Piece *p = &pieces[pieceCount++];
            float dx = (x + 0.5f - HEART_W/2.0f)*PIXEL;
            float dy = (y + 0.5f - HEART_H/2.0f)*PIXEL;
            p->pos = (Vector2){ HEART_CX + dx, HEART_CY + dy };
            p->vel = (Vector2){ dx*1.2f + GetRandomValue(-25, 25), dy*0.6f + GetRandomValue(-110, -30) };
            p->rot = 0;
            p->rotSpeed = (float)GetRandomValue(-200, 200);
        }
    heartBroken = true;
    Play(SND_BREAK, 1.0f);
}

static void UpdateHeart(float dt)
{
    heartTime += dt;

    if (!heartBroken && heartTime > 1.0f)
    {
        int idx = (int)(heartTime*9.0f/6.2832f);
        if (idx != heartBeatIdx) { heartBeatIdx = idx; Play(SND_BEAT, 1.0f); }
    }
    if (!heartCracked && heartTime >= HEART_CRACK_AT) { heartCracked = true; Play(SND_CRACK, 1.0f); }
    if (!heartBroken && heartTime >= HEART_BREAK_AT) BreakHeart();

    if (heartBroken)
        for (int i = 0; i < pieceCount; i++)
        {
            pieces[i].vel.y += 450.0f*dt;
            pieces[i].pos.x += pieces[i].vel.x*dt;
            pieces[i].pos.y += pieces[i].vel.y*dt;
            pieces[i].rot   += pieces[i].rotSpeed*dt;
        }
}

static void DrawHeart(void)
{
    if (!heartBroken)
    {
        float alpha = fminf(heartTime/1.0f, 1.0f);
        float beat = (heartTime > 1.0f) ? 0.07f*fmaxf(0, sinf(heartTime*9.0f)) : 0;
        float s = 1.0f + beat;

        for (int y = 0; y < HEART_H; y++)
            for (int x = 0; x < HEART_W; x++)
            {
                if (heartMap[y][x] != 'X') continue;
                float dx = (x + 0.5f - HEART_W/2.0f)*PIXEL*s;
                float dy = (y + 0.5f - HEART_H/2.0f)*PIXEL*s;
                float size = PIXEL*s + 1;
                DrawRectangleV((Vector2){ HEART_CX + dx - size/2, HEART_CY + dy - size/2 },
                               (Vector2){ size, size }, Fade(RED, alpha));
            }

        if (heartTime > HEART_CRACK_AT)
        {
            Vector2 pts[5] = { { HEART_CX, HEART_CY - 58 }, { HEART_CX - 9, HEART_CY - 28 },
                               { HEART_CX + 8, HEART_CY }, { HEART_CX - 7, HEART_CY + 28 },
                               { HEART_CX + 2, HEART_CY + 56 } };
            float f = (heartTime - HEART_CRACK_AT)/(HEART_BREAK_AT - HEART_CRACK_AT)*4.0f;
            for (int i = 0; i < 4; i++)
            {
                float k = fminf(fmaxf(f - i, 0.0f), 1.0f);
                if (k <= 0) break;
                Vector2 end = { pts[i].x + (pts[i+1].x - pts[i].x)*k, pts[i].y + (pts[i+1].y - pts[i].y)*k };
                DrawLineEx(pts[i], end, 4, BLACK);
            }
        }
    }
    else
    {
        float alpha = 1.0f - (heartTime - HEART_BREAK_AT)/(HEART_END - HEART_BREAK_AT - 0.6f);
        alpha = fminf(fmaxf(alpha, 0.0f), 1.0f);

        for (int i = 0; i < pieceCount; i++)
            DrawRectanglePro((Rectangle){ pieces[i].pos.x, pieces[i].pos.y, PIXEL, PIXEL },
                             (Vector2){ PIXEL/2.0f, PIXEL/2.0f }, pieces[i].rot, Fade(RED, alpha));
    }
}

// ---------- сцена ----------
void GameReset(void)
{
    for (int i = 0; i < TRUST_EVENTS; i++) trust[i] = 0;
    misses = 0;
    heartActive = false;
    inEnding = false;
    StartLine(L_FIRST);
}

static void Goto(int n)
{
    StartLine(n);
    if (lines[n].ending)
    {
        inEnding = true;
        EndingStart(TrustPercent() > 50);
    }
}

Scene GameScene(void)
{
    Scene next = SCENE_GAME;
    float dt = GetFrameTime();

    ClearBackground(BLACK);

#ifdef DEV   // для команды: F1 — концовка «верю», F2 — концовка «не верю»
    if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_F2))
    {
        for (int i = 0; i < TRUST_EVENTS; i++) trust[i] = IsKeyPressed(KEY_F1);
        heartActive = false;
        Goto(L_END);
    }
#endif

    if (inEnding) return EndingFrame(dt);

    if (heartActive)
    {
        UpdateHeart(dt);
        DrawHeart();
        if (heartTime >= HEART_END)
        {
            heartActive = false;
            StartLine(L_HEART_END);
        }
        return next;
    }

    const Line *l = &lines[line];

    if (l->puzzle != PZ_NONE)
    {
        if (PuzzleFrame(dt)) Goto(l->next);
        return next;
    }

    if (l->blackout > 0)
    {
        phaseTime += dt;
        if (phaseTime >= l->blackout) Goto(l->next);
        return next;
    }

    bool typed = (shown >= total);
    bool lastPage = (rowStart + pageRows >= rowCount);
    bool done = typed && lastPage;

    int before = (int)shown;
    if (!typed) shown += TYPE_SPEED*dt;
    if (shown >= 0 && (int)shown/BEEP_EVERY != before/BEEP_EVERY && (int)shown < total)
        Play(SND_TEXT, 0.9f + GetRandomValue(0, 20)/100.0f);
    if (l->glitchName) UpdateName();

    bool glitching = false;
    if (l->glitchUser && done)
    {
        phaseTime += dt;
        glitching = (phaseTime >= USER_GLITCH_AT);
        if (glitching) UpdateUserGlitch(dt);
        if (phaseTime >= USER_GLITCH_AT + USER_GLITCH_LEN)
        {
            Goto(l->next);
            return next;
        }
    }

    bool big = (l->nOpts > 2) || (l->nOpts > 0 && line != L_NAME);    // выбор отвечает игрок

    bool clicked = false;
    if (done && l->nOpts)
    {
        int old = choice;
        if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) choice--;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) choice++;

        float y = big ? 200.0f : 352.0f;
        if (l->nOpts > 2) y = 120.0f;
        for (int i = 0; i < l->nOpts; i++)          // мышь
        {
            float h = big ? optRowCount[i]*24.0f + 20.0f : LINE_H;
            if (CheckCollisionPointRec(GetMousePosition(), (Rectangle){ TEXT_X - 10, y - 6, TEXT_W, h - 4 }))
            {
                choice = i;
                clicked = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
            }
            y += h;
        }
        if (choice < 0) choice = 0;
        if (choice > l->nOpts - 1) choice = l->nOpts - 1;
        if (choice != old) Play(SND_MOVE, 1.0f);
    }
    else clicked = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    bool locked = (l->glitchUser && done);
    if ((IsKeyPressed(KEY_ENTER) || clicked) && !locked)
    {
        if (typed) Play(SND_OK, 1.0f);
        if (!typed) shown = (float)total;
        else if (!lastPage) SetPage(rowStart + PAGE_ROWS);
        else if (line == L_NAME)
        {
            if (choice == 0)
            {
                if (++misses >= HEART_AFTER) { trust[T_INTRO] = 0; StartHeart(); }
                else StartLine(L_NAME);
            }
            else { trust[T_INTRO] = 1; Goto(L_AFTER); }
        }
        else if (line == L_HELLO && (launches > 1 || lastEnding != END_NONE)) Goto(L_AGAIN);
        else if (l->nOpts)
        {
            trust[l->slot] = l->trusts[choice];
            Goto(l->branch[choice]);
        }
        else Goto(l->next);
        return next;                                  // новую реплику нарисуем в следующем кадре
    }

    if (!big)
    {
        DrawGhost(glitching);
        DrawRectangleLines(40, 255, 720, 175, WHITE);

        int remaining = shown > 0 ? (int)shown : 0;
        for (int i = 0; i < pageRows; i++)
        {
            const char *row = rows[rowStart + i];
            int count = GetCodepointCount(row);
            int n = remaining < count ? remaining : count;
            remaining -= n;

            Vector2 pos = { TEXT_X, TEXT_Y + i*LINE_H };
            const char *hit = (glitching && typed) ? strstr(row, PlayerName()) : NULL;
            if (hit) DrawRowGlitch(row, hit, pos);
            else DrawTextEx(gFont, TextSubtext(row, 0, Utf8Bytes(row, n)), pos, FONT_SIZE, 1, WHITE);
        }

        if (typed && !lastPage && ((int)(GetTime()*2.5) % 2 == 0))
            DrawTriangle((Vector2){ 722, 400 }, (Vector2){ 728, 408 }, (Vector2){ 734, 400 }, WHITE);

        if (done && l->glitchName)
        {
            float w = MeasureTextEx(gFont, rows[rowStart + pageRows - 1], FONT_SIZE, 1).x + FONT_SIZE*0.4f;
            Vector2 pos = { TEXT_X + w, TEXT_Y + (pageRows - 1)*LINE_H };
            if (w + NAME_LEN*FONT_SIZE > TEXT_W) pos = (Vector2){ TEXT_X, TEXT_Y + pageRows*LINE_H };
            DrawGlitchChars(name, NAME_LEN, &pos);
        }

        if (done && l->nOpts)
            for (int i = 0; i < l->nOpts; i++)
            {
                bool selected = (i == choice);
                TextFit(TextFormat("%s %s", selected ? ">" : "  ", l->opts[i]), TEXT_X, 352.0f + i*LINE_H,
                        FONT_SIZE, TEXT_W, selected ? YELLOW : WHITE);
            }
    }
    else
    {
        // большая рамка: отвечает игрок
        DrawRectangleLines(40, 90, 720, 340, WHITE);
        float qw = MeasureTextEx(gFont, textBuf, 22, 1).x;
        TextFit(textBuf, qw < 680 ? 400 - qw/2 : 60, 130, 22, 680, SKYBLUE);

        if (done)
        {
            float y = (l->nOpts > 2) ? 120.0f : 200.0f;
            for (int i = 0; i < l->nOpts; i++)
            {
                bool selected = (i == choice);
                Color c = selected ? YELLOW : WHITE;
                if (selected) Text(">", TEXT_X - 4, y, SMALL_SIZE, c);
                for (int r = 0; r < optRowCount[i]; r++)
                    Text(optRows[i][r], TEXT_X + 26, y + r*24.0f, SMALL_SIZE, c);
                y += optRowCount[i]*24.0f + 20.0f;
            }
        }
    }

    return next;
}
