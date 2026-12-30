#include "slope.h"
#include "editor_ui.h"
#include <math.h>

# define LISTEN_BTN (Rectangle){1110, 82, 160, 48}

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

    // le bouton d'ecoute flotte sur la grille
    if (CheckCollisionPointRec(GetMousePosition(), LISTEN_BTN))
        return (0);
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

// Rotate the visual bounds, including long and offset sprites. The anchor
// is the centre of the base cell because obj_rect rotates around that point.
static void rotate_selection(t_lvl *lvl,int turn)
{
    double left=1e20,top=1e20,right=-1e20,bottom=-1e20;
    for(size_t i=0;i<lvl->nb_obj;i++){
        t_obj *o=lvl->objs[i];
        if(!o->selected)continue;
        Rectangle r=object_bounds(o);
        left=fmin(left,r.x);top=fmin(top,r.y);
        right=fmax(right,r.x+r.width);bottom=fmax(bottom,r.y+r.height);
    }
    double cx=(left+right)/2,cy=(top+bottom)/2,sign=turn==1?1:-1;
    // Validate the entire transformation before changing any object.
    for(int pass=0;pass<2;pass++){
        for(size_t i=0;i<lvl->nb_obj;i++){
            t_obj *o=lvl->objs[i];
            if(!o->selected)continue;
            double h=o->w/2;
            double x=cx-sign*(o->y+h-cy)-h;
            double y=cy+sign*(o->x+h-cx)-h;
            if(x<-.01 || y+o->w>GROUND_Y+.01){
                celebrate("Outside level");return;
            }
            if(pass){
                o->x=fmax(0,x);o->y=fmin(y,GROUND_Y-o->w);
                o->rot=obj_rotate(o->rot,turn);
            }
        }
    }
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
static int object_hit(t_obj *o, Rectangle area)
{
    Rectangle r = object_bounds(o);
    if (obj_def(o->type)->kind == KIND_SLOPE)
        return slope_intersects(slope_shape(r, o->type, o->rot), area);
    return CheckCollisionRecs(area, r);
}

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
        Rectangle point = {end.x, end.y, 0.01f, 0.01f};

        if (click && object_hit(o, point))
            o->selected = !o->selected;
        else if (!click && object_hit(o, r))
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
        if (!object_hit(o, (Rectangle){mouse.x, mouse.y, 0.01f, 0.01f}))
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
        DrawLine(x, top, x, GROUND_Y, LIGHTGRAY);
    for (double y = GROUND_Y; y > top; y -= b)
        DrawLine(app->scroll, y, right, y, LIGHTGRAY);
    // depart du joueur
    DrawRectangleLines(PLAYER_SCREEN_X, GROUND_Y - b, b, b, RED);
}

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
            draw_obj(o->type, o->rot, o->x, o->y, o->w, &app->assets);
    }
    if (app->hitboxes)
        draw_obj_hitboxes(app->lvl, 0);
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
    {
        t_obj *o = app->lvl->objs[i];

        if (o->selected)
            DrawRectangleLinesEx(object_bounds(o), 4, ORANGE);
    }
    ghost(app);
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

// apercu transparent de l'objet dans la case visee
static void ghost(t_app *app)
{
    Vector2 m = mouse_world(app);
    double b = screen_pos_x(100);
    double x = floor(m.x / b) * b;
    double y = GROUND_Y - (floor((GROUND_Y - m.y) / b) + 1) * b;
    const t_def *d = obj_def(app->tool);
    Rectangle r = obj_rect(x, y, b, d->img, app->rot);

    if (!mouse_on_grid() || app->selecting || x < 0 || y >= GROUND_Y)
        return ;
    draw_obj_alpha(app->tool, app->rot, x, y, b, &app->assets, 0.45f);
    DrawRectangleLinesEx(r, 2, Fade(YELLOW_UI, 0.8f));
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
        app->message = "Save failed";
        return (0);
    }
    app->message = "Saved";
    celebrate("SAVED!");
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
    const char *text = "Unsaved level!";

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.7f));
    text_draw(text, (SCREEN_X - text_width(text, 40)) / 2, 200, 40, ORANGE);
    if (gd_button((Rectangle){390, 290, 500, 60}, "Save and leave", 28, 0))
    {
        if (save_level(app))
            leave_editor(app);
        else
            app->confirm = 0;
    }
    else if (gd_button((Rectangle){390, 370, 500, 60}, "Leave without saving", 28, 0))
        leave_editor(app);
    else if (gd_button((Rectangle){390, 450, 500, 60}, "Cancel", 28, 0)
        || IsKeyPressed(KEY_ESCAPE))
        app->confirm = 0;
}

// 1 au clic gauche, -1 au clic droit, 0 sinon
static int choice(Rectangle r, const char *label)
{
    int over = CheckCollisionPointRec(GetMousePosition(), r);

    gd_button(r, label, 22, 0);
    if (!over)
        return (0);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return (1);
    return (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? -1 : 0);
}

// bouton des reglages et choix de la musique
static void level_options(t_app *app)
{
    if (gd_button((Rectangle){8, 10, 90, 50}, "Level", 22, 0))
    {
        app->level_menu = 1;
        app->preview = 0;
        app->painting = 0;
        app->selecting = 0;
    }
    DrawRectangle(8, 62, 90, 8, app->lvl->bg);
    int step = choice((Rectangle){104, 10, 196, 50}, app->lvl->music[0]
        ? GetFileNameWithoutExt(app->lvl->music) : "No music");

    if (step)
    {
        music_next(app->lvl->music, step);
        app->preview = 0;
    }
}

// lance ou coupe l'ecoute, a partir du milieu de la vue
static void toggle_preview(t_app *app)
{
    app->preview = !app->preview;
    if (!app->preview)
        return (music_stop());
    // tout a gauche : depuis le debut du niveau
    double time = app->scroll <= 0 ? 0 : time_at_x(app->lvl,
            screen_pos_y(100), app->scroll + SCREEN_X / 2 / app->edit_zoom
            - screen_pos_y(100) / 2);
    double at = app->lvl->music_offset + time;

    music_start(app->lvl->music);
    music_once();
    if (music_time() < 0 || at >= music_length())
    {
        app->preview = 0;
        music_stop();
        celebrate(app->lvl->music[0] ? "SONG IS OVER HERE" : "NO MUSIC");
        return ;
    }
    music_seek(at);
}

// temps du niveau pendant l'ecoute
static double preview_time(t_app *app)
{
    return (fmax(0, music_time() - app->lvl->music_offset));
}

// barre a l'endroit du niveau ou en est la musique, la vue la suit
static void playhead(t_app *app)
{
    double time = preview_time(app);
    double size = screen_pos_y(100);

    if (!app->preview)
        return ;
    if (music_time() < 0)    // fin du morceau
    {
        app->preview = 0;
        return ;
    }
    double x = x_at_time(app->lvl, size, time) + size / 2;

    app->scroll = fmax(0, x - SCREEN_X / 2 / app->edit_zoom);
    float sx = (x - app->scroll) * app->edit_zoom;

    DrawRectangle(sx - 4, 70, 9, GROUND_Y - 70, BLACK);
    DrawRectangle(sx - 2, 70, 5, GROUND_Y - 70, YELLOW_UI);
    text_draw(TextFormat("%d:%02d", (int)time / 60, (int)time % 60),
        sx + 12, 80, 26, YELLOW_UI);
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
    if (app->level_menu)
    {
        DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
        draw_level(app);
        level_menu(app);
        return ;
    }
    static int help;

    if (IsKeyPressed(KEY_F1) || (help && IsKeyPressed(KEY_ESCAPE)))
    {
        help = !help;
        app->painting = 0;
        app->selecting = 0;
    }
    if (help)
    {
        draw_help();
        return ;
    }
    move_view(app);
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    // calcule la vue avant de dessiner le niveau
    if (app->preview && music_time() >= 0)
        app->scroll = fmax(0, x_at_time(app->lvl, screen_pos_y(100),
                preview_time(app)) - SCREEN_X / 2 / app->edit_zoom);
    draw_level(app);
    playhead(app);
    if (gd_button(LISTEN_BTN, app->preview ? "Stop" : "Listen", 26,
            app->preview) || IsKeyPressed(KEY_P))
        toggle_preview(app);
    palette(app);
    DrawRectangle(0, 0, SCREEN_X, 70, Fade(BLACK, 0.6f));
    level_options(app);
    if (app->level_menu)
        return ;
    // R : tourne la selection, ou a defaut l'objet a poser
    if (action_pressed(ACT_ROTATE))
    {
        int turn = shift ? 3 : 1;

        if (selected>1)
            rotate_selection(app->lvl,turn);
        else if(selected){
            for(size_t i=0;i<app->lvl->nb_obj;i++)
                if(app->lvl->objs[i]->selected)
                    app->lvl->objs[i]->rot=obj_rotate(app->lvl->objs[i]->rot,turn);
        }
        else
            app->rot = obj_rotate(app->rot, turn);
    }
    int mirror = 0;
    if (IsKeyPressed(KEY_F) || gd_button((Rectangle){790, GROUND_Y + 54, 142, 40},
            "Flip X (F)", 20, !selected && (app->rot & OBJ_FLIP_X)))
        mirror ^= OBJ_FLIP_X;
    if (IsKeyPressed(KEY_G) || gd_button((Rectangle){940, GROUND_Y + 54, 142, 40},
            "Flip Y (G)", 20, !selected && (app->rot & OBJ_FLIP_Y)))
        mirror ^= OBJ_FLIP_Y;
    if (mirror)
    {
        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected)
                app->lvl->objs[i]->rot ^= mirror;
        if (!selected)
            app->rot ^= mirror;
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
    if (gd_button((Rectangle){308, 10, 110, 50}, "Save", 24, 0)
        || action_pressed(ACT_SAVE) || (ctrl && IsKeyPressed(KEY_S)))
        save_level(app);
    // KEY_W : la touche marquee Z sur un clavier AZERTY
    if (gd_button((Rectangle){424, 10, 110, 50}, "Undo", 24, 0)
        || (ctrl && (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_W))))
        history_step(app, 0);
    if (gd_button((Rectangle){540, 10, 110, 50}, "Redo", 24, 0)
        || (ctrl && IsKeyPressed(KEY_Y)))
        history_step(app, 1);
    // KEY_Q : la touche marquee A sur un clavier AZERTY
    if (ctrl && (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_Q)))
        select_all(app->lvl);
    int copy = gd_button((Rectangle){656, 10, 100, 50}, "Copy", 24, 0);
    int paste = gd_button((Rectangle){762, 10, 100, 50}, "Paste", 24, 0);

    if (copy || (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X))))
        clip_copy(app->lvl);
    if (ctrl && IsKeyPressed(KEY_X))
        delete_selection(app->lvl);
    // souris hors de la grille : on colle au milieu de la vue
    Vector2 at = mouse_on_grid() ? mouse_world(app) : (Vector2){
        app->scroll + SCREEN_X / 2 / app->edit_zoom,
        GROUND_Y - app->scroll_y - screen_pos_y(100)};

    if (paste || (ctrl && IsKeyPressed(KEY_V)))
        clip_paste(app, at);
    if (ctrl && IsKeyPressed(KEY_D) && count_selected(app->lvl))
    {
        // copie decalee d'une case
        clip_copy(app->lvl);
        double b = screen_pos_x(100);
        double left = 1e18;
        double bottom = -1e18;

        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected)
            {
                t_obj *o = app->lvl->objs[i];

                left = fmin(left, o->x);
                bottom = fmax(bottom, o->y + o->h);
            }
        clip_paste(app, (Vector2){left + b * 1.01, bottom - b * 0.5});
    }
    if (IsKeyPressed(KEY_HOME))
        app->scroll = app->scroll_y = 0;
    int test = gd_button((Rectangle){868, 10, 100, 50}, "Test", 24, 0);

    text_draw(app->name, 982, 10, 22, RAYWHITE);
    text_draw(editor_unsaved(app) ? "unsaved" : "saved",
        982, 38, 20, editor_unsaved(app) ? ORANGE : GREEN);
    draw_celebration(app);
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