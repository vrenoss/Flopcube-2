#include "flop.h"
#include "font.h"
#include <math.h>

# define SPIN_TIME 0.45

float flop_spin(Rectangle r)
{
    static Rectangle hot;
    static double since;
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    int same = hot.x == r.x && hot.y == r.y && hot.width == r.width;

    if (over && !same)    // la souris arrive : on lance le tour
    {
        hot = r;
        since = GetTime();
    }
    else if (!over && same)
        hot = (Rectangle){0};
    double age = GetTime() - since;

    return (over && age < SPIN_TIME ? 360 * age / SPIN_TIME : 0);
}

int flop_button(Rectangle r, const char *label, Color fill, int spin)
{
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    float angle = spin ? flop_spin(r) : 0;
    float grow = over ? 3 : 0;
    float border = r.height < 45 ? 4 : 7;
    float w = r.width + 2 * grow;
    float h = r.height + 2 * grow;
    Vector2 c = {r.x + r.width / 2, r.y + r.height / 2};
    int size = r.height * 0.6f > 34 ? 34 : r.height * 0.6f;

    DrawRectanglePro((Rectangle){c.x, c.y, w, h},
        (Vector2){w / 2, h / 2}, angle, BLACK);
    DrawRectanglePro((Rectangle){c.x, c.y, w - 2 * border, h - 2 * border},
        (Vector2){w / 2 - border, h / 2 - border}, angle,
        over ? CLITERAL(Color){0xFF, 0xF0, 0x70, 0xFF} : fill);
    while (size > 12 && text_width(label, size) > r.width - 2 * border - 4)
        size--;
    text_spin(label, c, size, angle, BLACK);
    if (!over)
        return (0);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return (1);
    return (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? -1 : 0);
}

void draw_deco(const t_assets *assets)
{
    // x, y, taille, degres par seconde
    static const float items[][4] = {
        {110, 130, 80, 160}, {1170, 110, 66, -220}, {170, 330, 46, -300},
        {1185, 320, 90, 120}, {95, 510, 62, 240}, {1140, 520, 48, -180},
        {255, 205, 30, 360}, {1045, 240, 34, -360}
    };
    const Texture2D tex[4] = {assets->player, assets->objs[TEX_SPIKE],
        assets->objs[TEX_ORB_YELLOW], assets->objs[TEX_ORB_BLUE]};
    double t = GetTime();

    for (int i = 0; i < 8; i++)
    {
        Texture2D img = tex[i % 4];
        float s = items[i][2];
        // clignote une fois par seconde, pas plus vite
        int on = (int)(t * 2 + i) % 2;

        if (!img.id)
            continue ;
        DrawTexturePro(img, (Rectangle){0, 0, img.width, img.height},
            (Rectangle){items[i][0], items[i][1] + 8 * sinf(t * 3 + i), s, s},
            (Vector2){s / 2, s / 2}, fmod(t * items[i][3], 360),
            on ? WHITE : Fade(WHITE, 0.3f));
    }
}
