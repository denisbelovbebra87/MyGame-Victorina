// Общее для всех сцен: шрифт, текст, звуки, данные с компьютера, память между запусками
#ifndef COMMON_H
#define COMMON_H

#include "raylib.h"

#define TYPE_SPEED    20.0f     // букв в секунду
#define TRUST_EVENTS  7         // сколько выборов влияет на доверие (нечётное, чтобы не было ничьей)

enum { SND_TEXT, SND_MOVE, SND_OK, SND_BEAT, SND_CRACK, SND_BREAK, SND_APPEAR, SND_COUNT };
enum { T_INTRO, T_ASK, T_HINT, T_TAIL, T_DOOR, T_CLAIM, T_EYES };
enum { END_NONE, END_GRAVE, END_COMA };

extern Font gFont;
extern Camera2D gView;            // растягивает макет 800x450 на любой экран
extern int  trust[TRUST_EVENTS];   // 1 = поверил рассказчику, 0 = нет
extern int  settingsPokes;         // сколько раз трогали параметры
extern int  launches;              // какой это запуск игры
extern int  lastEnding;            // чем всё кончилось в прошлый раз

void CommonInit(void);
void UpdateView(void);
void CommonUnload(void);
void Play(int id, float pitch);

int  TrustPercent(void);
void SaveEnding(int ending);

const char *PlayerName(void);
// Заменяет {name} {pc} {time} {date} на данные этого компьютера
void Subst(const char *src, char *dst, int cap);

// Разбивает text на строки не шире maxWidth, возвращает число строк
int  WrapInto(char out[][256], int maxRows, const char *text, float maxWidth, float size);
float FitSize(const char *s, float size, float maxW);   // размер, при котором строка влезет
void Text(const char *s, float x, float y, float size, Color c);
void TextFit(const char *s, float x, float y, float size, float maxW, Color c);    // ужимает, если не влезает
void TextCenter(const char *s, float cx, float y, float size, Color c);
int  Utf8Bytes(const char *s, int letters);                                       // сколько байт в первых N буквах

#endif
