#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "common.h"

#define SAVE_FILE "declan.sav"   // удали этот файл, чтобы игра «забыла» игрока

Font gFont;
Camera2D gView = { .zoom = 1.0f };

// Вся игра нарисована в макете 800x450: здесь он вписывается в экран, мышь пересчитывается обратно
void UpdateView(void)
{
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float s = fminf(w/800.0f, h/450.0f);
    if (s <= 0) return;                                   // окно свёрнуто
    gView.zoom = s;
    gView.offset = (Vector2){ (w - 800*s)/2, (h - 450*s)/2 };
    SetMouseOffset(-(int)gView.offset.x, -(int)gView.offset.y);
    SetMouseScale(1.0f/s, 1.0f/s);
}
int trust[TRUST_EVENTS];
int settingsPokes = 0;
int launches = 1;
int lastEnding = END_NONE;

static Sound snd[SND_COUNT];
static char playerName[64] = "Player";
static char pcName[64] = "DESKTOP";

// ---------- шрифт ----------
static void LoadGameFont(void)
{
    int codes[95 + 2 + 64 + 4];
    int n = 0;
    for (int c = 32; c <= 126; c++) codes[n++] = c;
    codes[n++] = 0x401;
    codes[n++] = 0x451;
    for (int c = 0x410; c <= 0x44F; c++) codes[n++] = c;
    codes[n++] = 0x2014;
    codes[n++] = 0x2026;
    codes[n++] = 0xAB;
    codes[n++] = 0xBB;

    // свой шрифт из assets, а если его нет — системный с кириллицей
    const char *path = "assets/font.ttf";
    if (!FileExists(path)) path = "C:/Windows/Fonts/consola.ttf";
    gFont = FileExists(path) ? LoadFontEx(path, 96, codes, n) : GetFontDefault();
    SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
}

// ---------- имя игрока и компьютера ----------
static void ReadEnv(const char *var, char *out, int cap)
{
    out[0] = '\0';
#ifdef _WIN32
    // берём в Unicode, чтобы русские имена не превращались в мусор
    wchar_t wide[32];
    int i = 0;
    for (; var[i] && i < 31; i++) wide[i] = (wchar_t)var[i];
    wide[i] = 0;
    const wchar_t *w = _wgetenv(wide);
    int d = 0;
    for (int k = 0; w && w[k]; k++)
    {
        int size = 0;
        const char *u = CodepointToUTF8((int)w[k], &size);
        if (d + size >= cap) break;
        memcpy(out + d, u, size);
        d += size;
    }
    out[d] = '\0';
#else
    const char *v = getenv(var);
    if (v) snprintf(out, cap, "%s", v);
#endif
}

// Буквы, которые шрифт умеет рисовать: латиница, цифры, знаки, кириллица
static bool Drawable(const char *s)
{
    while (*s)
    {
        int size = 0;
        int c = GetCodepointNext(s, &size);
        if (!((c >= 32 && c <= 126) || (c >= 0x410 && c <= 0x44F) || c == 0x401 || c == 0x451)) return false;
        s += size;
    }
    return true;
}

static void LoadPlayer(void)
{
    char tmp[64];
    ReadEnv("USERNAME", tmp, sizeof tmp);                     // Windows
    if (!tmp[0]) ReadEnv("USER", tmp, sizeof tmp);            // Linux / macOS
    char *space = strchr(tmp, ' ');
    if (space) *space = '\0';
    if (tmp[0] >= 'a' && tmp[0] <= 'z') tmp[0] -= 32;
    if (tmp[0] && Drawable(tmp)) snprintf(playerName, sizeof playerName, "%s", tmp);

    ReadEnv("COMPUTERNAME", tmp, sizeof tmp);
    if (!tmp[0]) ReadEnv("HOSTNAME", tmp, sizeof tmp);
    if (tmp[0] && Drawable(tmp)) snprintf(pcName, sizeof pcName, "%s", tmp);
}

const char *PlayerName(void) { return playerName; }

void Subst(const char *src, char *dst, int cap)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char clockStr[16], dateStr[16];
    strftime(clockStr, sizeof clockStr, "%H:%M", t);
    strftime(dateStr, sizeof dateStr, "%d.%m.%Y", t);

    const char *keys[4] = { "{name}", "{pc}", "{time}", "{date}" };
    const char *vals[4] = { playerName, pcName, clockStr, dateStr };

    int d = 0;
    while (*src && d < cap - 1)
    {
        int k = 0;
        while (k < 4 && strncmp(src, keys[k], strlen(keys[k])) != 0) k++;
        if (k < 4)
        {
            for (const char *p = vals[k]; *p && d < cap - 1; p++) dst[d++] = *p;
            src += strlen(keys[k]);
        }
        else dst[d++] = *src++;
    }
    dst[d] = '\0';
}

// ---------- текст ----------
float FitSize(const char *s, float size, float maxW)
{
    float w = MeasureTextEx(gFont, s, size, 1).x;
    float gaps = (float)GetCodepointCount(s) - 1;      // промежутки между буквами не ужимаются
    if (w > maxW && w > gaps) size *= (maxW - gaps)/(w - gaps);
    return size;
}

void Text(const char *s, float x, float y, float size, Color c)
{
    if (x < 780) size = FitSize(s, size, 780 - x);     // за край экрана не вылезаем
    DrawTextEx(gFont, s, (Vector2){ x, y }, size, 1, c);
}

void TextFit(const char *s, float x, float y, float size, float maxW, Color c)
{
    Text(s, x, y, FitSize(s, size, maxW), c);
}

void TextCenter(const char *s, float cx, float y, float size, Color c)
{
    size = FitSize(s, size, 760);
    Text(s, cx - MeasureTextEx(gFont, s, size, 1).x/2, y, size, c);
}

int WrapInto(char out[][256], int maxRows, const char *text, float maxWidth, float size)
{
    int r = 0;
    out[0][0] = '\0';

    const char *p = text;
    while (*p)
    {
        char word[96];
        int wl = 0;
        while (*p && *p != ' ' && wl < 95) word[wl++] = *p++;
        word[wl] = '\0';
        while (*p == ' ') p++;
        if (wl == 0) break;

        char trial[360];
        if (out[r][0]) snprintf(trial, sizeof trial, "%s %s", out[r], word);
        else           snprintf(trial, sizeof trial, "%s", word);

        if (out[r][0] && r < maxRows - 1 && MeasureTextEx(gFont, trial, size, 1).x > maxWidth)
        {
            r++;
            snprintf(out[r], 256, "%s", word);
        }
        else snprintf(out[r], 256, "%.255s", trial);
    }
    return r + 1;
}

int Utf8Bytes(const char *s, int letters)
{
    int bytes = 0;
    for (int i = 0; i < letters && s[bytes] != '\0'; i++)
    {
        int size = 0;
        GetCodepointNext(s + bytes, &size);
        bytes += size;
    }
    return bytes;
}

// ---------- звуки (генерируем сами, файлы не нужны) ----------
// Волны: 0 — пульс, 1 — треугольник, 2 — 8-битный шум
static Sound MakeNotes(const float *freqs, int n, float noteDur, int wave, float duty, float vol)
{
    const int rate = 44100;
    int per = (int)(noteDur*rate);
    int frames = per*n;
    short *data = (short *)RL_MALLOC(frames*sizeof(short));
    float phase = 0, hold = 0;
    for (int i = 0; i < frames; i++)
    {
        int note = i/per;
        float t = (float)i/frames;
        float f = freqs[note];
        phase += f/rate;
        float ph = fmodf(phase, 1.0f);

        float v;
        if (wave == 0)      v = (ph < duty) ? 1.0f : -1.0f;
        else if (wave == 1) v = (ph < 0.5f) ? (4*ph - 1) : (3 - 4*ph);
        else { if (i % (int)(rate/f) == 0) hold = GetRandomValue(-1000, 1000)/1000.0f; v = hold; }

        v = roundf(v*7.0f)/7.0f;
        float attack = fminf(1.0f, (float)(i % per)/(rate*0.003f));
        float env = attack*(1.0f - t*0.85f);
        data[i] = (short)(v*env*vol*28000);
    }
    Wave w = { (unsigned int)frames, rate, 16, 1, data };
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

static void LoadSounds(void)
{
    float t1[] = { 330, 330, 330 };
    snd[SND_TEXT]   = MakeNotes(t1, 3, 0.014f, 0, 0.5f, 0.28f);
    float t2[] = { 523, 659 };
    snd[SND_MOVE]   = MakeNotes(t2, 2, 0.035f, 0, 0.25f, 0.30f);
    float t3[] = { 523, 659, 784, 1047 };
    snd[SND_OK]     = MakeNotes(t3, 4, 0.04f, 0, 0.25f, 0.32f);
    float t4[] = { 140, 120, 100, 85, 70, 60 };
    snd[SND_BEAT]   = MakeNotes(t4, 6, 0.03f, 1, 0, 0.95f);
    float t5[] = { 9000, 6000, 4000 };
    snd[SND_CRACK]  = MakeNotes(t5, 3, 0.05f, 2, 0, 0.45f);
    float t6[] = { 6000, 4500, 3500, 2800, 2200, 1800, 1400, 1100, 900, 700, 550, 450 };
    snd[SND_BREAK]  = MakeNotes(t6, 12, 0.05f, 2, 0, 0.65f);
    float t7[] = { 392, 494, 587, 784, 988, 1175 };
    snd[SND_APPEAR] = MakeNotes(t7, 6, 0.06f, 1, 0, 0.45f);
}

void Play(int id, float pitch)
{
    SetSoundPitch(snd[id], pitch);
    PlaySound(snd[id]);
}

// ---------- память между запусками (только свой маленький файл) ----------
static void WriteSave(void)
{
    SaveFileText(SAVE_FILE, (char *)TextFormat("%d %d\n", launches, lastEnding));
}

void SaveEnding(int ending)
{
    lastEnding = ending;
    WriteSave();
}

int TrustPercent(void)
{
    int sum = 0;
    for (int i = 0; i < TRUST_EVENTS; i++) sum += trust[i];
    return (sum*100 + TRUST_EVENTS/2)/TRUST_EVENTS;
}

void CommonInit(void)
{
    LoadGameFont();
    LoadSounds();
    LoadPlayer();
    if (FileExists(SAVE_FILE))
    {
        char *s = LoadFileText(SAVE_FILE);
        if (s && sscanf(s, "%d %d", &launches, &lastEnding) == 2) launches++;
        UnloadFileText(s);
    }
    WriteSave();
}

void CommonUnload(void)
{
    for (int i = 0; i < SND_COUNT; i++) UnloadSound(snd[i]);
    UnloadFont(gFont);
}
