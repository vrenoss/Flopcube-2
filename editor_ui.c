#include "slope.h"
#include "editor_ui.h"
#include <math.h>

// bouton dans le style du menu : jaune, gros bord noir, texte Comic Sans
int gd_button(Rectangle r, const char *label, int size, int active)
{
    int over = CheckCollisionPointRec(GetMousePosition(), r);
    Rectangle d = r;

    if (over)    // grossit un peu au survol
        d = (Rectangle){r.x - 2, r.y - 2, r.width + 4, r.height + 4};
    DrawRectangleRec(d, BLACK);
    DrawRectangle(d.x + 5, d.y + 5, d.width - 10, d.height - 10,
        active ? ORANGE : over ? YELLOW_HOVER : YELLOW_UI);
    while (size > 12 && text_width(label, size) > r.width - 16)
        size--;
    BeginScissorMode(d.x + 5, d.y + 5, d.width - 10, d.height - 10);
    text_draw(label, r.x + (r.width - text_width(label, size)) / 2,
        r.y + (r.height - size) / 2, size, BLACK);
    EndScissorMode();
    return (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

// categories : ajouter un nouvel objet dans la bonne ligne
typedef struct s_cat
{
    const char  *name;
    int         count;
    t_type      items[10];
} t_cat;

static const t_cat g_cats[] = {
    {"Blocks", 9, {OBJ_BLOCK1, OBJ_BLOCK2, OBJ_BLOCK3, OBJ_BLOCK4,
        OBJ_BLOCK5, OBJ_BLOCK6, OBJ_BLOCK7, OBJ_BLOCK8, OBJ_SLAB}},
    {"Slopes", 4, {OBJ_SLOPE, OBJ_SLOPE_2, OBJ_SLOPE_LONG, OBJ_SLOPE_LONG_2}},
    {"Spikes", 1, {OBJ_SPIKE}},
    {"Orbs & pads", 6, {OBJ_ORB_YELLOW, OBJ_ORB_BLUE, OBJ_PAD_YELLOW,
        OBJ_PAD_BLUE, OBJ_ORB_GREEN, OBJ_ORB_BLACK}},
    {"Portals", 9, {OBJ_PORTAL_CUBE, OBJ_PORTAL_SHIP, OBJ_PORTAL_BALL,
        OBJ_PORTAL_WAVE, OBJ_PORTAL_UFO, OBJ_PORTAL_INVERT,
        OBJ_PORTAL_NORMAL, OBJ_MINI, OBJ_FULL}},
    {"Speed", 3, {OBJ_SPEED_1, OBJ_SPEED_2, OBJ_SPEED_3}},
    {"Start", 1, {OBJ_STARTPOS}},
};
# define CATS (int)(sizeof g_cats / sizeof g_cats[0])

static void icon(t_app *app, t_type type, Rectangle s)
{
    const t_def *d = obj_def(type);
    double scale = 48 / fmax(d->img.width, d->img.height);
    Rectangle r = obj_rect(0, 0, scale, d->img, app->rot);
    draw_obj(type, app->rot, s.x + 35 - r.x - r.width / 2,
        s.y + 38 - r.y - r.height / 2, scale, &app->assets);
}

// barre du bas : onglets de categories puis les objets
void palette(t_app *app)
{
    static int cat;
    const char *name = obj_def(app->tool)->name;
    int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int old = cat;

    DrawRectangle(0, GROUND_Y, SCREEN_X, 5, BLACK);
    if (IsKeyPressed(KEY_TAB))
        cat = (cat + (shift ? CATS - 1 : 1)) % CATS;
    for (int c = 0; c < CATS; c++)
        if (gd_button((Rectangle){12 + c * 170, GROUND_Y + 10, 162, 38},
                g_cats[c].name, 22, c == cat))
            cat = c;
    if (cat != old)
        app->tool = g_cats[cat].items[0];
    for (int k = 0; k < g_cats[cat].count; k++)
    {
        t_type type = g_cats[cat].items[k];
        Rectangle s = {12 + k * 76, GROUND_Y + 54, 70, 74};
        int over = CheckCollisionPointRec(GetMousePosition(), s);

        if ((k < 9 && IsKeyPressed(KEY_ONE + k))
            || (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            app->tool = type;
        if (over)
            name = obj_def(type)->name;
        DrawRectangleRec(s, app->tool == type ? ORANGE : BLACK);
        DrawRectangle(s.x + 5, s.y + 5, 60, 64, over ? GRAY : DARK_BG);
        icon(app, type, s);
        if (k < 9)
            text_draw(TextFormat("%d", k + 1), s.x + 8, s.y + 5, 14, RAYWHITE);
    }
    text_draw(name, 1090, GROUND_Y + 66, 18, BLACK);
    text_draw(TextFormat("%d objects    F1: shortcuts",
            (int)app->lvl->nb_obj), 790, GROUND_Y + 100, 20, BLACK);
}

static const char *g_party;
static double g_party_time = -10;

void celebrate(const char *text)
{
    g_party = text;
    g_party_time = GetTime();
}

// effet "new best" : sauvegarde, copie, et tous les 50 objets
void draw_celebration(t_app *app)
{
    static t_lvl *lvl;
    static size_t record;

    if (lvl != app->lvl)
    {
        lvl = app->lvl;
        record = lvl->nb_obj;
    }
    if (lvl->nb_obj > record)
    {
        if (lvl->nb_obj / 50 > record / 50)
            celebrate(TextFormat("%d OBJECTS!", (int)(lvl->nb_obj / 50 * 50)));
        record = lvl->nb_obj;
    }
    float age = GetTime() - g_party_time;

    if (age < 1.3f)
        draw_popup(g_party, 150, 60, age);
}

// presse-papiers : garde d'un niveau a l'autre
static t_obj *g_clip;
static size_t g_clip_count;

void clip_copy(t_lvl *lvl)
{
    double left = 1e18;
    double bottom = -1e18;
    double b = screen_pos_x(100);
    size_t n = 0;
    t_obj *clip = malloc((lvl->nb_obj + 1) * sizeof *clip);

    if (!clip)
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        if (lvl->objs[i]->selected)
        {
            clip[n] = *lvl->objs[i];
            left = fmin(left, clip[n].x);
            bottom = fmax(bottom, clip[n].y + clip[n].h);
            n++;
        }
    if (!n)    // rien de selectionne : on garde l'ancienne copie
    {
        free(clip);
        return ;
    }
    // positions relatives, calees sur la grille
    left = floor(left / b + 0.001) * b;
    bottom = GROUND_Y - floor((GROUND_Y - bottom) / b + 0.001) * b;
    for (size_t i = 0; i < n; i++)
    {
        clip[i].x -= left;
        clip[i].y -= bottom;
    }
    free(g_clip);
    g_clip = clip;
    g_clip_count = n;
    celebrate("COPIED!");
}

// colle avec le coin bas gauche dans la case visee, et selectionne
void clip_paste(t_app *app, Vector2 at)
{
    double b = screen_pos_x(100);
    double x = fmax(0, floor(at.x / b)) * b;
    double y = GROUND_Y - fmax(0, floor((GROUND_Y - at.y) / b)) * b;

    if (!g_clip_count)
        return ;
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        app->lvl->objs[i]->selected = 0;
    for (size_t i = 0; i < g_clip_count; i++)
    {
        t_obj *o = malloc(sizeof *o);

        if (!o)
            return ;
        *o = g_clip[i];
        o->x += x;
        o->y += y;
        o->selected = 1;
        add_obj(o, app->lvl);
    }
}

void select_all(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = 1;
}

void draw_help(void)
{
    static const char *lines[] = {
        "Ctrl+C / X / V: copy, cut, paste",
        "Ctrl+D: duplicate      Ctrl+A: select all",
        "Ctrl+Z / Y: undo, redo      Ctrl+S: save",
        "Tab / Shift+Tab: change category      1 to 9: object",
        "Home: back to start      Ctrl+wheel: zoom",
        "Shift+drag: select      R: rotate      F/G: flip X/Y",
        "P: listen from here      F1 or Esc: close",
    };

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.8f));
    text_draw("Shortcuts", 530, 90, 46, YELLOW_UI);
    for (int i = 0; i < 7; i++)
        text_draw(lines[i], 320, 190 + i * 52, 28, RAYWHITE);
}
