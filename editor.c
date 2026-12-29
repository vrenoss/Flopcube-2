#include "app.h"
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
        Rectangle box = {o->x, o->y, o->w, o->h};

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

// molette : haut/bas, Maj + molette : gauche/droite, Ctrl + molette : zoom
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
        app->scroll -= wheel * screen_pos_x(100);
    else
        app->scroll_y += wheel * screen_pos_y(100);
    drag_view(app);
    // on ne sort pas du niveau : ni a gauche, ni sous le sol
    if (app->scroll < 0)
        app->scroll = 0;
    if (app->scroll_y < 0)
        app->scroll_y = 0;
    if (app->scroll_y > 250 * screen_pos_y(100))
        app->scroll_y = 250 * screen_pos_y(100);
}

// pose ou efface un objet dans la case sous la souris
static void paint(t_app *app, int erase)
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
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        // effacer : l'objet sous la souris, meme decale. poser : meme case
        if (erase ? CheckCollisionPointRec(mouse,
                (Rectangle){o->x, o->y, o->w, o->h})
            : fabs(o->x - x) < 1 && fabs(o->y - y) < 1)
        {
            if (!erase && o->type == app->tool && o->rot == app->rot)
                return ;
            free(o);
            lvl->objs[i] = lvl->objs[--lvl->nb_obj];
            break ;
        }
    }
    if (erase)
        return ;
    add_obj(create_obj(x, y, b, app->tool, app->rot), lvl);
}

// dessine en coordonnees du niveau (a l'interieur de BeginMode2D)
static void draw_grid(t_app *app)
{
    double b = screen_pos_x(100);
    double right = app->scroll + SCREEN_X / app->edit_zoom;
    double top = GROUND_Y - app->scroll_y - GROUND_Y / app->edit_zoom;

    for (double x = floor(app->scroll / b) * b; x < right; x += b)
        DrawLine(x, top, x, GROUND_Y, LIGHTGRAY);
    for (double y = GROUND_Y; y > top; y -= b)
        DrawLine(app->scroll, y, right, y, LIGHTGRAY);
    // depart du joueur
    DrawRectangleLines(PLAYER_SCREEN_X, GROUND_Y - b, b, b, RED);
}

static void draw_level(t_app *app)
{
    Camera2D camera = {.offset = {0, GROUND_Y},
        .target = {app->scroll, GROUND_Y - app->scroll_y}, .zoom = app->edit_zoom};

    BeginMode2D(camera);
    draw_grid(app);
    draw_objs(app->lvl, &app->assets, 0);
    if (app->hitboxes)
        draw_obj_hitboxes(app->lvl, 0);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];

        if (o->selected)
            DrawRectangleLinesEx((Rectangle){o->x, o->y, o->w, o->h}, 4, ORANGE);
    }
    if (app->selecting)
    {
        Rectangle r = zone(app->select_start, mouse_world(app));

        DrawRectangleRec(r, Fade(YELLOW_UI, 0.3f));
        DrawRectangleLinesEx(r, 2 / app->edit_zoom, YELLOW_HOVER);
    }
    EndMode2D();
    // le sol, par-dessus la grille
    DrawRectangle(0, GROUND_Y, SCREEN_X, SCREEN_Y - GROUND_Y, YELLOW_UI);
}

// barre du bas : un bouton par objet, avec sa texture et la rotation choisie
static void palette(t_app *app)
{
    for (int i = 0; i < OBJ_COUNT; i++)
    {
        Rectangle slot = {12 + i * 74, GROUND_Y + 30, 70, 70};
        int over = CheckCollisionPointRec(GetMousePosition(), slot);

        if ((i < 9 && IsKeyPressed(KEY_ONE + i))
            || (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            app->tool = i;
        DrawRectangleRec(slot, over ? YELLOW_HOVER : DARK_BG);
        if (obj_def(i)->img.height > 1)
            draw_texture_rect(app->assets.objs[obj_def(i)->tex],
                (Rectangle){slot.x + 24, slot.y + 4, 22, 62},
                0, GREEN);
        else
            draw_obj(i, app->rot, slot.x + 13, slot.y + 13, 44, &app->assets);
        if ((int)app->tool == i)
            DrawRectangleLinesEx(slot, 5, ORANGE);
    }
}

void editor_screen(t_app *app)
{
    int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int selected = count_selected(app->lvl);

    move_view(app);
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    draw_level(app);
    palette(app);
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
    if (button(app, BTN_SAVE,
            (Rectangle){330, 10, 180, 50}, "SAUVER") || action_pressed(ACT_SAVE)
        || (ctrl && IsKeyPressed(KEY_S)))
    {
        MakeDirectory(CUSTOM_DIR);
        app->message = save_lvl(app->lvl, TextFormat(CUSTOM_DIR "/%s.lvl", app->name))
            ? "Sauvegarde OK" : "Echec de la sauvegarde";
    }
    DrawText(TextFormat("%s  %s", app->name, app->message),
        530, 10, 20, BLACK);
    DrawText("clic G/D : poser/effacer  Maj : selectionner  "
        "molette : deplacer  Ctrl : zoom", 530, 34, 16, GRAY);
    DrawText("ECHAP : menu  (autres touches : menu TOUCHES)",
        530, 52, 16, GRAY);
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
    if (action_pressed(ACT_TEST))
    {
        app->selecting = 0;
        start_play(app, EDITOR);
    }
    else if (IsKeyPressed(KEY_ESCAPE))
    {
        if (selected)
            clear_selection(app->lvl);
        else
            app->screen = MENU;
    }
}