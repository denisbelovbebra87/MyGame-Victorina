#include "ui.h"
#include "common.h"

bool Button(Rectangle r, const char *label)
{
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? DARKGRAY : LIGHTGRAY);
    float size = FitSize(label, 22, r.width - 12);
    float w = MeasureTextEx(gFont, label, size, 1).x;
    Text(label, r.x + (r.width - w)/2, r.y + (r.height - size)/2, size, hover ? RAYWHITE : BLACK);
    bool click = hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (click) Play(SND_MOVE, 1.0f);
    return click;
}
