#include "app.h"
#include "edit_tools.h"
#include <math.h>

// convertit la position de la souris en coordonnees du niveau
static Vector2 mouse_world(t_app *app)
{
    Vector2 m = GetMousePosition();

    return (Vector2){app->scroll + m.x / app->edit_zoom,
        GROUND_Y - app->scroll_y + (m.y - GROUND_Y) / app->edit_zoom};
}

// vrai si la souris est sur la grille, pas sur les boutons ni la barre
static int mouse_on_grid(void)
{
    float y = GetMousePosition().y;

    return (y >= 70 && y < GROUND_Y);
}

static int count_selected(t_lvl *lvl)
{
    int n = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
        n += lvl->objs[i]->selected;
    return n;
}

static void clear_selection(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = 0;
}

static void delete_selection(t_lvl *lvl)
{
    size_t kept = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        if (lvl->objs[i]->selected)
            free(lvl->objs[i]);
        else
            lvl->objs[kept++] = lvl->objs[i];
    }
    lvl->nb_obj = kept;
}

static Rectangle zone(Vector2 a, Vector2 b)
{
    return (Rectangle){fminf(a.x, b.x), fminf(a.y, b.y),
        fabsf(a.x - b.x), fabsf(a.y - b.y)};
}

static Rectangle object_bounds(t_obj *o)
{
    return obj_rect(o->x, o->y, o->w, obj_def(o->type)->img, o->rot);
}

// deplace la selection de (dx, dy) cases, sans sortir du niveau
static void move_selection(t_lvl *lvl, double dx, double dy)
{
    double b = screen_pos_x(100);

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (o->selected && (o->x + dx * b < -0.01
                || o->y + o->h + dy * b > GROUND_Y + 0.01))
            return ;
    }
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (o->selected)
        {
            o->x += dx * b;
            o->y += dy * b;
        }
    }
}

// Maj + clic : ajoute ou retire un objet. Maj + glisser : zone
static void select_objs(t_app *app)
{
    Vector2 end = mouse_world(app);
    Rectangle r = zone(app->select_start, end);
    // en dessous de 8 pixels a l'ecran, c'est un simple clic
    int click = r.width * app->edit_zoom < 8 && r.height * app->edit_zoom < 8;

    if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        return ;
    if (!click)
        clear_selection(app->lvl);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];
        Rectangle box = object_bounds(o);

        if (click && CheckCollisionPointRec(end, box))
            o->selected = !o->selected;
        else if (!click && CheckCollisionRecs(r, box))
            o->selected = 1;
    }
    app->selecting = 0;
}

// clic molette maintenu : on tire le niveau avec la souris
static void drag_view(t_app *app)
{
    static Vector2 last;
    static int dragging;
    Vector2 m = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) && mouse_on_grid())
        dragging = 1;
    else if (dragging && IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
    {
        app->scroll -= (m.x - last.x) / app->edit_zoom;
        app->scroll_y += (m.y - last.y) / app->edit_zoom;
    }
    else
        dragging = 0;
    last = m;
}

// molette : gauche/droite, Maj + molette : haut/bas, Ctrl + molette : zoom
static void move_view(t_app *app)
{
    float wheel = GetMouseWheelMove();

    if (action_down(ACT_SCROLL_RIGHT))
        app->scroll += 800 * GetFrameTime() / app->edit_zoom;
    if (action_down(ACT_SCROLL_LEFT))
        app->scroll -= 800 * GetFrameTime() / app->edit_zoom;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))
    {
        Vector2 under = mouse_world(app);
        Vector2 m = GetMousePosition();

        app->edit_zoom += wheel * 0.1f;
        app->edit_zoom = app->edit_zoom < 0.4f ? 0.4f
            : app->edit_zoom > 2.0f ? 2.0f : app->edit_zoom;
        // le point sous la souris reste en place
        app->scroll = under.x - m.x / app->edit_zoom;
        app->scroll_y = GROUND_Y - under.y
            + (m.y - GROUND_Y) / app->edit_zoom;
    }
    else if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
        app->scroll_y += wheel * screen_pos_y(100);
    else
        app->scroll -= wheel * screen_pos_x(100);
    drag_view(app);
    // on ne sort pas du niveau : ni a gauche, ni sous le sol
    if (app->scroll < 0)
        app->scroll = 0;
    if (app->scroll_y < 0)
        app->scroll_y = 0;
    if (app->scroll_y > 250 * screen_pos_y(100))
        app->scroll_y = 250 * screen_pos_y(100);
}

// efface l'objet du dessus sous la souris, un seul par case et par clic
static void erase(t_app *app, Vector2 mouse, double x, double y)
{
    static double last_x;
    static double last_y;
    t_lvl *lvl = app->lvl;

    if (!IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && x == last_x && y == last_y)
        return ;
    last_x = x;
    last_y = y;
    for (size_t i = lvl->nb_obj; i-- > 0;)
    {
        t_obj *o = lvl->objs[i];

        // l'objet sous la souris, meme decale
        if (!CheckCollisionPointRec(mouse, (Rectangle){o->x, o->y, o->w, o->h}))
            continue ;
        free(o);
        // on garde l'ordre : il donne l'ordre d'affichage
        for (size_t j = i + 1; j < lvl->nb_obj; j++)
            lvl->objs[j - 1] = lvl->objs[j];
        lvl->nb_obj--;
        return ;
    }
}

// pose ou efface un objet dans la case sous la souris
static void paint(t_app *app, int erasing)
{
    Vector2 mouse = mouse_world(app);
    double b = screen_pos_x(100);
    int col = floor(mouse.x / b);
    int row = floor((GROUND_Y - mouse.y) / b);
    double x = col * b;
    double y = GROUND_Y - (row + 1) * b;
    t_lvl *lvl = app->lvl;

    if (col < 0 || col > 6000 || row < 0 || row > 255 || !mouse_on_grid())
        return ;
    if (erasing)
    {
        erase(app, mouse, x, y);
        return ;
    }
    // on empile ; seul un objet identique dans la case est ignore
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (fabs(o->x - x) < 1 && fabs(o->y - y) < 1
            && o->type == app->tool && o->rot == app->rot)
            return ;
    }
    add_obj(create_obj(x, y, b, app->tool, app->rot), lvl);
}

// montre le sol et le plafond que donnera chaque portail de mode
static void draw_bands(t_app *app)
{
    double b = screen_pos_x(100);

    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];
        t_kind kind = obj_def(o->type)->kind;
        double low;
        double high;

        if (kind <= KIND_PORTAL_CUBE || kind > KIND_PORTAL_UFO)
            continue ;
        mode_band(MODE_CUBE + (kind - KIND_PORTAL_CUBE), o->y - b / 2, b,
            &low, &high);
        DrawRectangle(o->x, low, 12 * b, 3, Fade(YELLOW_UI, 0.7f));
        DrawRectangle(o->x, high, 12 * b, 3, Fade(YELLOW_UI, 0.7f));
    }
}

// dessine en coordonnees du niveau (a l'interieur de BeginMode2D)
static void draw_grid(t_app *app)
{
    double b = screen_pos_x(100);
    double right = app->scroll + SCREEN_X / app->edit_zoom;
    double top = GROUND_Y - app->scroll_y - GROUND_Y / app->edit_zoom;

    for (double x = floor(app->scroll / b) * b; x < right; x += b)
        DrawLine(x, top, x, GROUND_Y, Fade(WHITE, 0.13f));
    for (double y = GROUND_Y; y > top; y -= b)
        DrawLine(app->scroll, y, right, y, Fade(WHITE, 0.13f));
    // depart du joueur
    DrawRectangleLines(PLAYER_SCREEN_X, GROUND_Y - b, b, b, RED);
    DrawRectangle(app->scroll, GROUND_Y, right - app->scroll, 4, YELLOW_UI);
}

# define PANEL DARK_BG

static void ghost(t_app *app);

static void draw_level(t_app *app)
{
    Camera2D camera = {.offset = {0, GROUND_Y},
        .target = {app->scroll, GROUND_Y - app->scroll_y}, .zoom = app->edit_zoom};

    BeginMode2D(camera);
    draw_grid(app);
    draw_bands(app);
    draw_objs(app->lvl, &app->assets, 0);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];

        if (o->type == OBJ_STARTPOS)
            draw_obj(o->type, 0, o->x, o->y, o->w, &app->assets);
    }
    if (app->hitboxes)
        draw_obj_hitboxes(app->lvl, 0);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];

        if (o->selected)
            {
            DrawRectangleRec(object_bounds(o), Fade(ORANGE, 0.25f));
            DrawRectangleLinesEx(object_bounds(o), 3, ORANGE);
        }
    }
    ghost(app);
    if (app->selecting)
    {
        Rectangle r = zone(app->select_start, mouse_world(app));

        DrawRectangleRec(r, Fade(YELLOW_UI, 0.3f));
        DrawRectangleLinesEx(r, 2 / app->edit_zoom, YELLOW_HOVER);
    }
    EndMode2D();
    // le panneau du bas, par-dessus la grille
    DrawRectangle(0, GROUND_Y, SCREEN_X, SCREEN_Y - GROUND_Y, PANEL);
    DrawRectangle(0, GROUND_Y, SCREEN_X, 5, BLACK);
}

// les objets ranges par categorie ; 0 termine la liste (OBJ_SPIKE vaut 0,
// d'ou le decalage de 1)
# define ITEM(type) ((type) + 1)
# define NB_TABS 5

static const char *g_tab_names[NB_TABS] = {
    "blocs", "piques", "pads/orbs", "portails", "sp\u00e9cial"
};

static const int g_tabs[NB_TABS][10] = {
    {ITEM(OBJ_BLOCK1), ITEM(OBJ_BLOCK2), ITEM(OBJ_BLOCK3), ITEM(OBJ_BLOCK4),
        ITEM(OBJ_BLOCK5), ITEM(OBJ_BLOCK6), ITEM(OBJ_BLOCK7),
        ITEM(OBJ_BLOCK8), ITEM(OBJ_SLAB)},
    {ITEM(OBJ_SPIKE)},
    {ITEM(OBJ_PAD_YELLOW), ITEM(OBJ_PAD_BLUE), ITEM(OBJ_ORB_YELLOW),
        ITEM(OBJ_ORB_BLUE)},
    {ITEM(OBJ_PORTAL_CUBE), ITEM(OBJ_PORTAL_SHIP), ITEM(OBJ_PORTAL_BALL),
        ITEM(OBJ_PORTAL_UFO), ITEM(OBJ_PORTAL_WAVE),
        ITEM(OBJ_PORTAL_NORMAL), ITEM(OBJ_PORTAL_INVERT)},
    {ITEM(OBJ_SPEED_1), ITEM(OBJ_SPEED_2), ITEM(OBJ_SPEED_3),
        ITEM(OBJ_STARTPOS)}
};

static int g_tab;

static void show_tab_of(t_type type)
{
    for (int t = 0; t < NB_TABS; t++)
        for (int k = 0; g_tabs[t][k]; k++)
            if (g_tabs[t][k] == (int)ITEM(type))
                g_tab = t;
}

// le bouton du jeu, sans le 360 pour rester pratique
static int ui_button(Rectangle r, const char *label, Color color)
{
    return (flop_button(r, label, color, 0));
}

static void draw_slot(t_app *app, t_type type, Rectangle slot, int number)
{
    const t_def *d = obj_def(type);
    int over = CheckCollisionPointRec(GetMousePosition(), slot);

    DrawRectangleRec(slot, over ? RAYWHITE : YELLOW_UI);
    DrawRectangleLinesEx(slot, 5, BLACK);
    // la case choisie clignote
    if (app->tool == type)
        DrawRectangleLinesEx(slot, 5,
            (int)(GetTime() * 3) % 2 ? FLOP_RED : RAYWHITE);
    if (d->img.height > 1)    // portails : image en hauteur
        draw_texture_rect(app->assets.objs[d->tex], (Rectangle){
            slot.x + 17, slot.y + 8, 26, 70}, 0, GREEN);
    else
        draw_obj(type, app->rot, slot.x + 9, slot.y + 22, 42, &app->assets);
    text_draw(TextFormat("%d", number), slot.x + 8, slot.y + 6, 14, BLACK);
}

static void palette(t_app *app)
{
    for (int t = 0; t < NB_TABS; t++)
    {
        Rectangle r = {10 + t * 116, GROUND_Y + 8, 112, 30};

        if (ui_button(r, g_tab_names[t], t == g_tab ? RAYWHITE : YELLOW_UI) > 0)
            g_tab = t;
    }
    if (IsKeyPressed(KEY_TAB))
        g_tab = (g_tab + 1) % NB_TABS;
    for (int k = 0; g_tabs[g_tab][k]; k++)
    {
        t_type type = g_tabs[g_tab][k] - 1;
        Rectangle slot = {10 + k * 64, GROUND_Y + 44, 60, 84};

        if (IsKeyPressed(KEY_ONE + k) || (IsMouseButtonPressed(
                    MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(
                    GetMousePosition(), slot)))
            app->tool = type;
        draw_slot(app, type, slot, k + 1);
    }
}

// vise la case sous la souris, ou le milieu de la vue
static void paste_here(t_app *app)
{
    Vector2 m = mouse_on_grid() ? mouse_world(app) : (Vector2){
        app->scroll + SCREEN_X / 2 / app->edit_zoom,
        GROUND_Y - app->scroll_y - 100};
    double b = screen_pos_x(100);
    double row = fmax(0, floor((GROUND_Y - m.y) / b));

    edit_paste(app->lvl, fmax(0, floor(m.x / b)) * b,
        GROUND_Y - (row + 1) * b);
}

// boutons et raccourcis : copier, coller, miroir...
static void actions(t_app *app, int ctrl)
{
    static const char *labels[10] = {"copier", "coller", "couper",
        "dupliquer", "tout choisir", "miroir h", "miroir v",
        "tourner", "effacer", "pipette"};
    static const char *tips[10] = {"Ctrl+C", "Ctrl+V : colle sous la souris",
        "Ctrl+X", "Ctrl+D", "Ctrl+A", "F", "G", "R", "Suppr",
        "E : reprend l'objet sous la souris"};
    int done[10] = {0};
    const char *tip = NULL;

    for (int i = 0; i < 10; i++)
    {
        Rectangle r = {598 + (i % 5) * 100, GROUND_Y + 8 + (i / 5) * 62,
            96, 56};

        done[i] = ui_button(r, labels[i], i == 8 ? FLOP_RED : YELLOW_UI) > 0;
        if (CheckCollisionPointRec(GetMousePosition(), r))
            tip = tips[i];
    }
    done[0] |= ctrl && IsKeyPressed(KEY_C);
    done[1] |= ctrl && IsKeyPressed(KEY_V);
    done[2] |= ctrl && IsKeyPressed(KEY_X);
    done[3] |= ctrl && IsKeyPressed(KEY_D);
    // KEY_Q : la touche marquee A sur un clavier AZERTY
    done[4] |= ctrl && (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_Q));
    done[5] |= !ctrl && IsKeyPressed(KEY_F);
    done[6] |= !ctrl && IsKeyPressed(KEY_G);
    done[9] |= !ctrl && IsKeyPressed(KEY_E);
    if (done[0] || done[2])
        edit_copy(app->lvl);
    if (done[2] || done[8])
        delete_selection(app->lvl);
    if (done[1])
        paste_here(app);
    if (done[3])
        edit_duplicate(app->lvl);
    if (done[4])
        edit_select_all(app->lvl);
    if (done[5] || done[6])
        edit_mirror(app->lvl, done[6]);
    if (done[7])
    {
        int any = 0;

        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected && ++any)
                app->lvl->objs[i]->rot = (app->lvl->objs[i]->rot + 1) % 4;
        if (!any)
            app->rot = (app->rot + 1) % 4;
    }
    // pipette : l'objet du dessus sous la souris, ou parmi la selection
    if (done[9])
        for (size_t i = app->lvl->nb_obj; i-- > 0;)
        {
            t_obj *o = app->lvl->objs[i];

            if (mouse_on_grid() ? CheckCollisionPointRec(mouse_world(app),
                    object_bounds(o)) : o->selected)
            {
                app->tool = o->type;
                app->rot = o->rot;
                show_tab_of(o->type);
                break ;
            }
        }
    text_draw(obj_def(app->tool)->name, 1102, GROUND_Y + 12, 20, YELLOW_UI);
    text_draw(TextFormat("%d objets", (int)app->lvl->nb_obj), 1102,
        GROUND_Y + 44, 18, RAYWHITE);
    text_draw(TextFormat("%d choisis", count_selected(app->lvl)), 1102,
        GROUND_Y + 68, 18, ORANGE);
    text_draw(TextFormat("%d copi\u00e9s", edit_clipboard_size()), 1102,
        GROUND_Y + 92, 18, SKYBLUE);
    if (tip)    // le raccourci du bouton survole
    {
        DrawRectangle(590, GROUND_Y - 34, text_width(tip, 18) + 20, 28, PANEL);
        text_draw(tip, 600, GROUND_Y - 30, 18, RAYWHITE);
    }
}

// apercu transparent de l'objet dans la case visee
static void ghost(t_app *app)
{
    Vector2 m = mouse_world(app);
    double b = screen_pos_x(100);
    double x = floor(m.x / b) * b;
    double y = GROUND_Y - (floor((GROUND_Y - m.y) / b) + 1) * b;
    const t_def *d = obj_def(app->tool);
    Rectangle r = obj_rect(x, y, b, d->img, app->rot);
    Texture2D tex = app->assets.objs[d->tex];
    double w = d->img.width * b;
    double h = d->img.height * b;

    if (!mouse_on_grid() || app->selecting || app->previewing || x < 0 || y >= GROUND_Y)
        return ;
    if (tex.id)
        DrawTexturePro(tex, (Rectangle){0, 0, tex.width, tex.height},
            (Rectangle){r.x + r.width / 2, r.y + r.height / 2, w, h},
            (Vector2){w / 2, h / 2}, app->rot * 90, Fade(WHITE, 0.45f));
    DrawRectangleLinesEx((Rectangle){x, y, b, b}, 2, Fade(YELLOW_UI, 0.8f));
}

int editor_unsaved(t_app *app)
{
    return (lvl_hash(app->lvl) != app->saved_hash);
}

static int save_level(t_app *app)
{
    MakeDirectory(CUSTOM_DIR);
    if (!save_lvl(app->lvl, TextFormat(CUSTOM_DIR "/%s.lvl", app->name)))
    {
        app->message = "Echec de la sauvegarde";
        return (0);
    }
    app->message = "Sauvegarde OK";
    app->saved_hash = lvl_hash(app->lvl);
    // si les objets ont change, l'ancien record ne vaut plus
    const char *path = TextFormat(CUSTOM_DIR "/%s.lvl", app->name);
    char copy[512];
    TextCopy(copy, path);
    t_stats stats = stats_load(copy, app->lvl);
    stats_save(copy, &stats);
    return (1);
}

static void leave_editor(t_app *app)
{
    app->confirm = 0;
    app->screen = app->quit_after ? QUIT : MENU;
}

static void confirm_box(t_app *app)
{
    const char *text = "Niveau non sauvegarde !";

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.7f));
    text_draw(text, (SCREEN_X - text_width(text, 40)) / 2, 200, 40, ORANGE);
    if (button(app, BTN_LEVEL, (Rectangle){390, 290, 500, 60},
            "Sauvegarder et quitter"))
    {
        if (save_level(app))
            leave_editor(app);
        else
            app->confirm = 0;
    }
    else if (button(app, BTN_LEVEL, (Rectangle){390, 370, 500, 60},
            "Quitter sans sauvegarder"))
        leave_editor(app);
    else if (button(app, BTN_LEVEL, (Rectangle){390, 450, 500, 60}, "annuler")
        || IsKeyPressed(KEY_ESCAPE))
        app->confirm = 0;
}

// couleur du fond et musique du niveau
static void level_options(t_app *app)
{
    static const Color colors[] = {
        {0x1A, 0x1A, 0x2E, 255}, {0x28, 0x7D, 0xFF, 255},
        {0x7B, 0x2F, 0xF7, 255}, {0xE9, 0x3C, 0xAC, 255},
        {0xE5, 0x39, 0x35, 255}, {0xF5, 0x7C, 0x00, 255},
        {0x2E, 0x9E, 0x44, 255}, {0x00, 0x97, 0xA7, 255},
        {0x00, 0x00, 0x00, 255}
    };
    int count = sizeof colors / sizeof colors[0];
    int current = 0;
    int step = ui_button((Rectangle){10, 10, 90, 50}, "", YELLOW_UI);

    for (int i = 0; i < count; i++)
        if (ColorToInt(colors[i]) == ColorToInt(app->lvl->bg))
            current = i;
    if (step)
        app->lvl->bg = colors[(current + step + count) % count];
    text_draw("fond", 19, 25, 20, BLACK);
    DrawRectangle(62, 20, 30, 30, app->lvl->bg);
    DrawRectangleLinesEx((Rectangle){62, 20, 30, 30}, 3, BLACK);
    step = ui_button((Rectangle){105, 10, 125, 50}, app->lvl->music[0]
        ? GetFileNameWithoutExt(app->lvl->music) : "Aucune musique", YELLOW_UI);
    if (step)
        music_next(app->lvl->music, step);
}

// lance l'ecoute depuis la partie du niveau affichee
static void start_preview(t_app *app)
{
    double size = screen_pos_x(100);
    double x = app->scroll + 0.1 * SCREEN_X / app->edit_zoom;

    if (x < PLAYER_SCREEN_X)
        x = PLAYER_SCREEN_X;
    app->previewing = 1;
    app->painting = 0;
    app->selecting = 0;
    app->preview_time = level_time_at(app->lvl, size, x);
    music_start(app->lvl->music);
    music_seek(app->preview_time);
    app->skip_frame = 1;    // le temps passe a chercher ne compte pas
}

// la barre avance comme le joueur, avec les changements de vitesse
static void preview_screen(t_app *app)
{
    double size = screen_pos_x(100);
    double view = SCREEN_X / app->edit_zoom;
    double end = 0;

    if (app->skip_frame)
        app->skip_frame = 0;
    else
        app->preview_time += GetFrameTime();
    // le bord avant du joueur : la barre touche un portail quand il agit
    double front = level_x_at(app->lvl, size, app->preview_time) + size;

    if (front - app->scroll > 0.45 * view || front < app->scroll)
        app->scroll = front - 0.45 * view;
    if (app->scroll < 0)
        app->scroll = 0;
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    draw_level(app);
    float x = (front - app->scroll) * app->edit_zoom;

    DrawRectangle(x - 2, 70, 5, SCREEN_Y - 70, GREEN);
    DrawRectangle(0, 0, SCREEN_X, 70, PANEL);
    int stop = ui_button((Rectangle){235, 10, 90, 50}, "stop", FLOP_RED) > 0;
    int minutes = app->preview_time / 60;

    text_draw(TextFormat("%d:%05.2f", minutes,
            app->preview_time - 60 * minutes), 350, 18, 32, RAYWHITE);
    text_draw(app->lvl->music[0] ? GetFileNameWithoutExt(app->lvl->music)
        : "Aucune musique choisie", 520, 24, 22, YELLOW_UI);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        if (app->lvl->objs[i]->x > end)
            end = app->lvl->objs[i]->x;
    // fin a la fin de la musique ; sans musique, apres le dernier objet
    double length = music_length();
    int over = length > 0 ? app->preview_time >= length - 0.05
        : front > end + SCREEN_X && app->preview_time > 10;

    if (stop || over || IsKeyPressed(KEY_ESCAPE) || action_pressed(ACT_PREVIEW))
    {
        app->previewing = 0;
        music_stop();
    }
}

void editor_screen(t_app *app)
{
    int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int selected = count_selected(app->lvl);

    // fenetre ouverte : le niveau est affiche mais plus modifiable
    if (app->confirm)
    {
        DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
        draw_level(app);
        app->painting = 0;
        app->selecting = 0;
        confirm_box(app);
        return ;
    }
    if (app->previewing)
    {
        preview_screen(app);
        return ;
    }
    move_view(app);
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    draw_level(app);
    palette(app);
    DrawRectangle(0, 0, SCREEN_X, 70, PANEL);
    level_options(app);
    // R : tourne la selection, ou a defaut l'objet a poser
    if (action_pressed(ACT_ROTATE))
    {
        int turn = shift ? 3 : 1;

        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected)
                app->lvl->objs[i]->rot = (app->lvl->objs[i]->rot + turn) % 4;
        if (!selected)
            app->rot = (app->rot + turn) % 4;
    }
    if (action_pressed(ACT_DELETE))
        delete_selection(app->lvl);
    int ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (!ctrl)
    {
        // 1 case, ou 0,1 case avec Maj
        double step = shift ? 0.1 : 1.0;

        move_selection(app->lvl,
            step * (action_repeat(ACT_RIGHT) - action_repeat(ACT_LEFT)),
            step * (action_repeat(ACT_DOWN) - action_repeat(ACT_UP)));
    }
    actions(app, ctrl);
    if (ui_button((Rectangle){335, 10, 100, 50}, "sauver", YELLOW_UI) > 0
        || action_pressed(ACT_SAVE) || (ctrl && IsKeyPressed(KEY_S)))
        save_level(app);
    // KEY_W : la touche marquee Z sur un clavier AZERTY
    if (ui_button((Rectangle){445, 10, 90, 50}, "annuler", YELLOW_UI) > 0
        || (ctrl && (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_W))))
        history_step(app, 0);
    if (ui_button((Rectangle){540, 10, 90, 50}, "refaire", YELLOW_UI) > 0
        || (ctrl && IsKeyPressed(KEY_Y)))
        history_step(app, 1);
    int listen = ui_button((Rectangle){235, 10, 90, 50}, "\u00e9couter",
            YELLOW_UI) > 0;
    int test = ui_button((Rectangle){640, 10, 90, 50}, "tester", YELLOW_UI) > 0;

    text_draw(TextFormat("%s  -  %s", app->name, editor_unsaved(app)
            ? "non sauvegard\u00e9" : "sauvegard\u00e9"), 750, 6, 20,
        editor_unsaved(app) ? ORANGE : GREEN);
    text_draw("Clic G/D : poser/effacer   Maj : choisir   Tab : cat\u00e9gorie",
        750, 30, 15, RAYWHITE);
    text_draw("Molette : avancer   Maj+molette : monter   Ctrl+molette : zoom",
        750, 48, 15, RAYWHITE);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && mouse_on_grid())
    {
        if (shift)
        {
            app->selecting = 1;
            app->select_start = mouse_world(app);
            app->painting = 0;
        }
        else if (selected)
        {
            // le premier clic sans Maj ne fait que deselectionner
            clear_selection(app->lvl);
            app->painting = 0;
        }
        else
            app->painting = 1;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        app->painting = 1;
    if (app->selecting)
        select_objs(app);
    else if (app->painting && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        paint(app, 0);
    else if (app->painting && IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        paint(app, 1);
    history_update(app);
    if (listen || action_pressed(ACT_PREVIEW))
    {
        start_preview(app);
        return ;
    }
    if (test || action_pressed(ACT_TEST))
    {
        app->selecting = 0;
        start_play(app, EDITOR);
    }
    else if (IsKeyPressed(KEY_ESCAPE))
    {
        if (selected)
            clear_selection(app->lvl);
        else if (editor_unsaved(app))
        {
            app->confirm = 1;
            app->quit_after = 0;
        }
        else
            app->screen = MENU;
    }
}