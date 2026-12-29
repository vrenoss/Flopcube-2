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

        if (kind <= KIND_PORTAL_CUBE)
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
    draw_bands(app);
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
        Rectangle slot = {12 + (i % 11) * 62,
            GROUND_Y + 6 + (i / 11) * 62, 58, 58};
        int over = CheckCollisionPointRec(GetMousePosition(), slot);

        if ((i < 9 && IsKeyPressed(KEY_ONE + i))
            || (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            app->tool = i;
        DrawRectangleRec(slot, over ? YELLOW_HOVER : DARK_BG);
        // portail sans image : draw_obj sait le dessiner lui-meme
        if (obj_def(i)->img.height > 1
            && !app->assets.objs[obj_def(i)->tex].id)
            draw_obj(i, 0, slot.x + 20, slot.y + 38, 18, &app->assets);
        else if (obj_def(i)->img.height > 1)
            draw_texture_rect(app->assets.objs[obj_def(i)->tex],
                (Rectangle){slot.x + 20, slot.y + 3, 18, 52},
                0, GREEN);
        else
            draw_obj(i, app->rot, slot.x + 10, slot.y + 10, 38, &app->assets);
        if ((int)app->tool == i)
            DrawRectangleLinesEx(slot, 5, ORANGE);
    }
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
    else if (button(app, BTN_LEVEL, (Rectangle){390, 450, 500, 60}, "Annuler")
        || IsKeyPressed(KEY_ESCAPE))
        app->confirm = 0;
}

// 1 au clic gauche, -1 au clic droit, 0 sinon
static int choice(Rectangle r, const char *label)
{
    int over = CheckCollisionPointRec(GetMousePosition(), r);

    DrawRectangleRec(r, over ? YELLOW_HOVER : YELLOW_UI);
    BeginScissorMode(r.x, r.y, r.width, r.height);
    text_draw(label, r.x + 8, r.y + (r.height - 18) / 2, 18, BLACK);
    EndScissorMode();
    if (!over)
        return (0);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return (1);
    return (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? -1 : 0);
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
    int step = choice((Rectangle){10, 10, 100, 50}, "Fond");

    for (int i = 0; i < count; i++)
        if (ColorToInt(colors[i]) == ColorToInt(app->lvl->bg))
            current = i;
    if (step)
        app->lvl->bg = colors[(current + step + count) % count];
    DrawRectangle(70, 20, 30, 30, app->lvl->bg);
    step = choice((Rectangle){115, 10, 205, 50}, app->lvl->music[0]
        ? GetFileNameWithoutExt(app->lvl->music) : "Aucune musique");
    if (step)
        music_next(app->lvl->music, step);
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
    move_view(app);
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    draw_level(app);
    palette(app);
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
    if (button(app, BTN_SAVE,
            (Rectangle){330, 10, 180, 50}, "SAUVER") || action_pressed(ACT_SAVE)
        || (ctrl && IsKeyPressed(KEY_S)))
        save_level(app);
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
        else if (editor_unsaved(app))
        {
            app->confirm = 1;
            app->quit_after = 0;
        }
        else
            app->screen = MENU;
    }
}