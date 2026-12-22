// Пять головоломок. Это и есть «викторина»: все ответы прозвучали в рассказе про статью.
#include <string.h>
#include "raylib.h"
#include "common.h"
#include "puzzles.h"

static Puzzle kind;
static const char *say;        // что говорит рассказчик под головоломкой
static float solvedTimer;
static bool solved;
static int progress;
static int lever[3];
static char code[8];
static bool doorChosen;

void PuzzleStart(Puzzle p)
{
    kind = p;
    say = "";
    solved = false;
    solvedTimer = 0;
    progress = 0;
    lever[0] = lever[1] = lever[2] = 0;
    code[0] = '\0';
    doorChosen = false;
}

static void Win(const char *msg)  { solved = true; say = msg; Play(SND_OK, 1.0f); }
static void Fail(const char *msg) { say = msg; Play(SND_CRACK, 0.8f); }

// строка-кнопка на чёрном фоне
static bool Row(Rectangle r, const char *label, Color c)
{
    bool hover = !solved && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleLinesEx(r, 1, hover ? YELLOW : GRAY);
    float size = FitSize(label, 20, r.width - 16);
    float w = MeasureTextEx(gFont, label, size, 1).x;
    Text(label, r.x + (r.width - w)/2, r.y + (r.height - size)/2, size, hover ? YELLOW : c);
    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

// Головоломка 1: найти в досье строчку, которая врёт (статья 2019, а не 2018)
static void Archive(void)
{
    static const char *const items[5] = {
        "Уотсон Клаус Деклан, родился в 1962 году",
        "Институт Прикладной Неопределённости открыт в 2004",
        "«Каждый выбор — имеет последствие» — статья 2018 года",
        "Опыт «Цепочка» проведён в 1997 году",
        "Специализация: принятие решений, когнитивная психология",
    };
    TextCenter("ДОСЬЕ. Одна строчка врёт", 400, 30, 26, WHITE);
    for (int i = 0; i < 5; i++)
        if (Row((Rectangle){ 80, 80.0f + i*52, 640, 42 }, items[i], (solved && i == 2) ? RED : WHITE))
        {
            if (i == 2) Win("Да. Статья вышла в 2019. А 2018...");
            else Fail("Эта строчка чистая. Или мне так кажется. Смотри ещё.");
        }
}

// Головоломка 2: три вопроса в правильном порядке
static void Order(void)
{
    static const char *const q[3] = {
        "Смогу ли я жить с худшим исходом?",
        "Кого это коснётся, кроме меня?",
        "Что я закрываю этим выбором?",
    };
    static const int place[3] = { 2, 0, 1 };      // на каком месте должен быть каждый вопрос
    TextCenter("Три вопроса. По порядку", 400, 40, 26, WHITE);
    for (int i = 0; i < 3; i++)
    {
        bool done = place[i] < progress;
        const char *label = done ? TextFormat("%d. %s", place[i] + 1, q[i]) : q[i];
        if (Row((Rectangle){ 100, 110.0f + i*66, 600, 50 }, label, done ? GREEN : WHITE) && !done)
        {
            if (place[i] == progress)
            {
                progress++;
                Play(SND_MOVE, 1.0f + progress*0.15f);
                if (progress == 3) Win("Слышно отлично.");
            }
            else { progress = 0; Fail("Нет. Порядок другой. Сначала — не про тебя."); }
        }
    }
}

// Головоломка 3: собрать «выбор-поворот» (глубоко, широко, без пути назад)
static void Cascade(void)
{
    static const char *const names[3] = { "След тянется", "Заденет", "Вернуть назад" };
    static const char *const vals[3][2] = {
        { "один день", "годы" }, { "только меня", "многих" }, { "легко", "почти нельзя" } };
    TextCenter("Собери выбор-поворот", 400, 30, 26, WHITE);
    for (int i = 0; i < 3; i++)
    {
        TextFit(names[i], 110, 102.0f + i*60, 20, 295, WHITE);
        if (Row((Rectangle){ 420, 90.0f + i*60, 270, 44 }, vals[i][lever[i]], WHITE))
        {
            lever[i] ^= 1;
            Play(SND_MOVE, 1.0f);
        }
    }
    // круги на воде: чем тяжелее выбор, тем их больше
    int weight = lever[0] + lever[1] + lever[2];
    for (int i = 0; i <= weight; i++) DrawCircleLines(150, 310, 10.0f + i*10, Fade(SKYBLUE, 0.9f - i*0.2f));
    if (Row((Rectangle){ 300, 285, 200, 50 }, "Запустить", YELLOW))
    {
        if (weight == 3) Win("Волна пошла. Обратно её уже не собрать.");
        else Fail("Это мелкая рябь. Поворот выглядит тяжелее.");
    }
}

// Головоломка 4: год открытия института (2004)
static void Code(void)
{
    TextCenter("Год, когда открылось место,", 400, 30, 22, WHITE);
    TextCenter("где изучают, как выбор меняет реальность", 400, 58, 22, WHITE);
    char shownCode[16] = "_ _ _ _";
    for (int i = 0; code[i]; i++) shownCode[i*2] = code[i];
    TextCenter(shownCode, 400, 105, 36, YELLOW);

    int len = (int)strlen(code);
    int digit = -1;
    int ch = GetCharPressed();
    if (ch >= '0' && ch <= '9') digit = ch - '0';
    for (int i = 0; i < 10; i++)
    {
        int cell = (i == 0) ? 10 : i - 1;           // 1-9 сеткой, 0 внизу
        float x = 300.0f + (cell % 3)*70, y = 160.0f + (cell/3)*46;
        if (Row((Rectangle){ x, y, 60, 40 }, TextFormat("%d", i), WHITE)) digit = i;
    }
    if (!solved && digit >= 0 && len < 4)
    {
        code[len] = (char)('0' + digit);
        code[len + 1] = '\0';
        Play(SND_TEXT, 1.0f + digit*0.05f);
        if (len + 1 == 4)
        {
            if (strcmp(code, "2004") == 0) Win("Замок щёлкнул.");
            else { code[0] = '\0'; Fail("Не тот год. Про институт речь уже шла."); }
        }
    }
}

// Головоломка 5: три двери. Рассказчик советует неправильную — идти ли за ним?
static void Doors(void)
{
    static const char *const years[3] = { "1991", "1997", "2004" };
    TextCenter("В какой год мелкие решения", 400, 28, 22, WHITE);
    TextCenter("впервые поменяли чужие пути?", 400, 56, 22, WHITE);
    TextCenter("«Мой совет — правая. Честно»", 400, 92, 18, SKYBLUE);
    for (int i = 0; i < 3; i++)
    {
        Rectangle d = { 150.0f + i*200, 130, 110, 200 };
        bool hover = !solved && CheckCollisionPointRec(GetMousePosition(), d);
        DrawRectangleRec(d, (solved && i == 1) ? (Color){ 230, 230, 200, 255 } : (Color){ 60, 40, 30, 255 });
        DrawRectangleLinesEx(d, 3, hover ? YELLOW : WHITE);
        DrawCircle((int)d.x + 90, 235, 5, GOLD);
        TextCenter(years[i], d.x + 55, 340, 22, hover ? YELLOW : WHITE);
        if (hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        {
            if (!doorChosen) { doorChosen = true; trust[T_DOOR] = (i == 2); }   // считается первый выбор
            if (i == 1) Win("Открыто.");
            else if (i == 2) Fail("Там стена. Ой. Я был уверен.");
            else Fail("Заперто. Этот год тут ни при чём.");
        }
    }
}

bool PuzzleFrame(float dt)
{
    switch (kind)
    {
        case PZ_ARCHIVE: Archive(); break;
        case PZ_ORDER:   Order();   break;
        case PZ_CASCADE: Cascade(); break;
        case PZ_CODE:    Code();    break;
        case PZ_DOORS:   Doors();   break;
        default: return true;
    }
    char rows[2][256];
    int n = WrapInto(rows, 2, say, 720, 20);
    for (int i = 0; i < n; i++) TextCenter(rows[i], 400, 385 + i*24.0f, 20, SKYBLUE);

#ifdef DEV
    if (IsKeyPressed(KEY_F3)) { if (kind == PZ_DOORS && !doorChosen) trust[T_DOOR] = 0; return true; }
#endif
    if (solved) solvedTimer += dt;
    return solvedTimer > 1.8f;
}
