#include "slope.h"
#include "editor_ui.h"
#include <math.h>
#include <string.h>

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
    {"Blocks", 10, {OBJ_BLOCK1, OBJ_BLOCK2, OBJ_BLOCK3, OBJ_BLOCK4,
        OBJ_BLOCK5, OBJ_BLOCK6, OBJ_BLOCK7, OBJ_BLOCK8, OBJ_SLAB, OBJ_WHITE}},
    {"Slopes", 4, {OBJ_SLOPE, OBJ_SLOPE_2, OBJ_SLOPE_LONG, OBJ_SLOPE_LONG_2}},
    {"Spikes", 6, {OBJ_SPIKE, OBJ_FLAT, OBJ_PIT, OBJ_SAW, OBJ_SAW_PINK, OBJ_SAW_GOLD}},
    {"Orbs & pads", 10, {OBJ_ORB_YELLOW, OBJ_ORB_BLUE, OBJ_PAD_YELLOW,
        OBJ_PAD_BLUE, OBJ_ORB_GREEN, OBJ_ORB_BLACK, OBJ_ORB_RED, OBJ_ORB_PURPLE, OBJ_PAD_RED, OBJ_PAD_PURPLE}},
    {"Portals", 10, {OBJ_PORTAL_CUBE, OBJ_PORTAL_SHIP, OBJ_PORTAL_BALL,
        OBJ_PORTAL_WAVE, OBJ_PORTAL_UFO, OBJ_PORTAL_INVERT,
        OBJ_PORTAL_NORMAL, OBJ_MINI, OBJ_FULL, OBJ_PORTAL_ROBOT}},
    {"Speed", 4, {OBJ_SPEED_HALF, OBJ_SPEED_1, OBJ_SPEED_2, OBJ_SPEED_3}},
    {"Triggers", 6, {OBJ_COLOR, OBJ_STARTPOS, OBJ_MOVE, OBJ_ALPHA, OBJ_ROTATE, OBJ_TOGGLE}},
};
# define CATS (int)(sizeof g_cats / sizeof g_cats[0])

static void icon(t_app *app, t_type type, Rectangle s)
{
    const t_def *d = obj_def(type);
    double scale = 48 / fmax(d->img.width, d->img.height);
    if(IS_SAW(type))scale=18;
    Rectangle r = obj_rect(0, 0, scale, d->img, app->rot);
    draw_obj(type, app->rot, s.x + 35 - r.x - r.width / 2,
        s.y + 38 - r.y - r.height / 2, scale, &app->assets);
}

// barre du bas : onglets de categories puis les objets
void palette(t_app *app)
{
    static int cat;
    if(app->tool==OBJ_BLOCK1)cat=0;
    const char *name = obj_def(app->tool)->name;
    int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int old = cat;


    if (IsKeyPressed(KEY_TAB))
        cat = (cat + (shift ? CATS - 1 : 1)) % CATS;
    for (int c = 0; c < CATS; c++)
        if (gd_button((Rectangle){18 + c * 178, 588, 170, 38},
                g_cats[c].name, 22, c == cat))
            cat = c;
    if (cat != old)
        app->tool = g_cats[cat].items[0];
    for (int k = 0; k < g_cats[cat].count; k++)
    {
        t_type type = g_cats[cat].items[k];
        Rectangle s = {18 + k * 77, 633, 70, 74};
        int over = CheckCollisionPointRec(GetMousePosition(), s);

        if ((IsKeyPressed(k == 9 ? KEY_ZERO : KEY_ONE + k))
            || (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            app->tool = type;
        if (over)
            name = obj_def(type)->name;
        DrawRectangleRec(s, app->tool == type ? ORANGE : BLACK);
        DrawRectangle(s.x + 5, s.y + 5, 60, 64, over ? GRAY : DARK_BG);
        icon(app, type, s);
        if (k < 10)
            text_draw(TextFormat("%d", (k + 1)%10), s.x + 8, s.y + 5, 14, RAYWHITE);
    }
    text_draw(name, 1100, 644, 18, BLACK);
    text_draw("F1 Help", 1140, 676, 17, BLACK);
}

static const char *g_party;
static double g_party_time = -10;

void celebrate(const char *text)
{
    g_party = text;
    g_party_time = GetTime();
}

void draw_celebration(t_app *app)
{
    (void)app;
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
            groups_retain(clip+n);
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
    for(size_t i=0;i<g_clip_count;i++)groups_release(g_clip+i);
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
    static int remap[65536];
    static unsigned char used[65536];
    memset(remap,0,sizeof remap);memset(used,0,sizeof used);
    for(size_t i=0;i<app->lvl->nb_obj;i++)used[app->lvl->objs[i]->link]=1;
    int next=1;
    for (size_t i = 0; i < g_clip_count; i++)
    {
        t_obj *o = malloc(sizeof *o);

        if (!o)
            return ;
        *o = g_clip[i];
        groups_retain(o);
        if(o->link && !remap[o->link]){
            while(next<=65535 && used[next])next++;
            if(next<=65535)remap[o->link]=next++;
        }
        o->link=remap[o->link];
        if(app->lvl->filter)o->layer=app->lvl->filter-1;
        o->x += x;
        o->y += y;
        o->selected = 1;
        add_obj(o, app->lvl);
    }
}

void select_all(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = editable(lvl,lvl->objs[i]);
    lvl->selected_count=-1;
}

void draw_help(void)
{
    static const char *lines[] = {
        "Ctrl+C / X / V: copy, cut, paste",
        "Ctrl+D: duplicate      Ctrl+A: select all",
        "Ctrl+Z / Y: undo, redo      Ctrl+S: save",
        "Tab / Shift+Tab: change category      1 to 0: object",
        "Home: back to start      Ctrl+wheel: zoom",
        "Shift+drag: select      R: rotate      F/G: flip X/Y",
        "Edit: select or drag with Free move. Step: 1 to 1/40",
        "P: listen from here      F1 or Esc: close",
    };

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.8f));
    text_draw("Shortcuts", 530, 90, 46, YELLOW_UI);
    for (int i = 0; i < 8; i++)
        text_draw(lines[i], 320, 190 + i * 52, 28, RAYWHITE);
}
