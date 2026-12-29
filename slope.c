#include "slope.h"
#include <math.h>

// Le coin droit du triangle tourne avec la case d'ancrage.
Slope slope_shape(Rectangle b, t_type type, int rot)
{
    int corner = ((type == OBJ_SLOPE_MIRROR ? 3 : 2) + (rot & OBJ_ROT_MASK)) % 4;
    if (rot & OBJ_FLIP_X) corner ^= 1;
    if (rot & OBJ_FLIP_Y) corner = 3 - corner;
    int right = corner == 1 || corner == 2;
    float base = corner >= 2 ? b.y + b.height : b.y;
    float tip = corner >= 2 ? b.y : b.y + b.height;
    Vector2 a = {b.x, right ? base : tip};
    Vector2 z = {b.x + b.width, right ? tip : base};
    Vector2 c = {right ? z.x : a.x, base};

    return (Slope){b, a, z, c, corner >= 2 ? 1 : -1,
        (z.y - a.y) / b.width};
}

// Apres les deux axes de la boite, tester la normale de la diagonale.
int slope_intersects(Slope s, Rectangle r)
{
    if (!CheckCollisionRecs(s.box, r))
        return 0;
    double x = s.corner.x == s.left.x ? fmax(r.x, s.left.x)
        : fmin(r.x + r.width, s.right.x);
    double y = s.left.y + s.gradient * (x - s.left.x);
    return s.side > 0 ? r.y + r.height > y : r.y < y;
}

void draw_slope(Slope s, float opacity, int outline)
{
    Vector2 a = s.left, b = s.right;
    if ((b.x-a.x)*(s.corner.y-a.y)-(b.y-a.y)*(s.corner.x-a.x) > 0)
    {
        a = s.right;
        b = s.left;
    }
    Color edge = outline ? BLUE : Fade(RAYWHITE, opacity);
    float width = outline ? 2 : fmaxf(1, fminf(s.box.width, s.box.height) * 0.045f);

    if (!outline)
        DrawTriangle(a, b, s.corner, Fade((Color){23, 30, 55, 255}, opacity));
    DrawLineEx(a, s.corner, width, edge);
    DrawLineEx(b, s.corner, width, edge);
    DrawLineEx(a, b, width, outline ? edge : Fade(SKYBLUE, opacity));
}
