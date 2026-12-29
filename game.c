#include "app.h"
#include "particles.h"

#define PHYSICS_DT (1.0 / PHYSICS_HZ)

// les pads, orbs et portails redeviennent utilisables
static void reset_objs(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->used = 0;
}

void clear_checkpoints(t_app *app)
{
    while (app->nb_cps)
        free(app->cps[--app->nb_cps].used);
}

static Vector2 center(const t_player *p)
{
    return ((Vector2){p->x + p->size / 2, p->y + p->size / 2});
}

// trainee du joueur selon son mode, une soixantaine de fois par seconde
static void player_particles(t_player *p, float dt)
{
    static float wait;
    Vector2 c = center(p);
    float s = p->size;

    wait += dt;
    if (wait < 1.0f / 60 || p->dead)
        return ;
    wait = 0;
    Vector2 back = {c.x - s / 2, c.y + p->grav * s * 0.45f};
    Vector2 v = {GetRandomValue(-120, -20), -p->grav * GetRandomValue(20, 140)};

    if (p->mode == MODE_SHIP)
        particles_add((Vector2){c.x - s * 0.6f, c.y}, v,
            p->held ? ORANGE : GRAY, 0.35f);
    else if (p->mode == MODE_WAVE)
        particles_add(c, (Vector2){v.x, GetRandomValue(-90, 90)}, SKYBLUE, 0.4f);
    else if (p->mode == MODE_UFO && p->held)
        particles_add((Vector2){c.x, c.y + p->grav * s * 0.4f},
            (Vector2){v.x, p->grav * 120}, ORANGE, 0.3f);
    else if (p->on_ground)
        particles_add(back, v, Fade(WHITE, 0.8f), 0.3f);
}

static int saved_run(t_app *app)    // un test depuis l'editeur ne compte pas
{
    return (app->back == SELECT);
}

static void new_attempt(t_app *app)
{
    app->attempt++;
    if (!saved_run(app))
        return ;
    app->stats.attempts++;
    stats_save(app->lvl_path, &app->stats);
}

// lance la musique exactement a l'instant ou en est le joueur
static void sync_music(t_app *app)
{
    music_start(app->lvl->music);
    music_seek(app->level_time);
    app->skip_frame = 1;    // le temps passe a chercher ne compte pas
}

// debut de l'essai : depart du niveau, ou startpos le plus loin
static void spawn(t_app *app)
{
    t_obj *start = find_startpos(app->lvl);

    reset_player(app->player);
    reset_objs(app->lvl);
    reset_camera(app);
    app->startpos = start != NULL;
    app->level_time = 0;
    if (!start)
        return ;
    app->level_time = apply_startpos(app->player, app->lvl, start);
    snap_camera(app);
}

static void restart(t_app *app)
{
    clear_checkpoints(app);
    spawn(app);
    app->accumulator = 0;
    app->done = 0;
    app->paused = 0;
    app->new_best = 0;
    particles_reset();
    new_attempt(app);
    sync_music(app);
}

void start_play(t_app *app, t_screen back)
{
    double end = 0;

    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        if (app->lvl->objs[i]->type != OBJ_STARTPOS
            && app->lvl->objs[i]->x > end)
            end = app->lvl->objs[i]->x;
    app->end_x = end + SCREEN_X / 2;
    app->back = back;
    app->painting = 0;
    app->practice = 0;
    app->attempt = 0;
    app->screen = PLAY;
    if (saved_run(app))
        app->stats = stats_load(app->lvl_path, app->lvl);
    restart(app);
}

static int percent(t_app *app, double x)
{
    double length = app->end_x - PLAYER_SCREEN_X;
    double part = length > 0 ? (x - PLAYER_SCREEN_X) / length : 0;

    return (part < 0 ? 0 : part > 1 ? 100 : (int)(part * 100));
}

// garde le meilleur pourcentage ; renvoie 1 si le record normal est battu
static int record(t_app *app, int value)
{
    int *best = app->practice ? &app->stats.practice : &app->stats.best;

    if (!saved_run(app) || app->startpos || value <= *best)
        return (0);
    *best = value;
    stats_save(app->lvl_path, &app->stats);
    if (app->practice)
        return (0);
    app->new_best = value;
    app->best_time = GetTime();
    return (1);
}

static void place_checkpoint(t_app *app)
{
    t_checkpoint *cp;
    char *used = malloc(app->lvl->nb_obj + 1);

    if (!used)
        return ;
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        used[i] = app->lvl->objs[i]->used;
    if (app->nb_cps == MAX_CHECKPOINTS)   // on oublie le plus ancien
    {
        free(app->cps[0].used);
        for (int i = 1; i < MAX_CHECKPOINTS; i++)
            app->cps[i - 1] = app->cps[i];
        app->nb_cps--;
    }
    cp = &app->cps[app->nb_cps++];
    particles_burst(center(app->player), GREEN, 20, 260, 0.45f);
    *cp = (t_checkpoint){*app->player, used, app->cam_y, app->cam_goal,
        app->level_time};
}

// apres une mort : dernier checkpoint en practice, sinon le debut
static void respawn(t_app *app)
{
    if (!app->practice)
    {
        restart(app);
        return ;
    }
    particles_reset();
    new_attempt(app);
    if (!app->nb_cps)
    {
        spawn(app);
        sync_music(app);
        return ;
    }
    t_checkpoint *cp = &app->cps[app->nb_cps - 1];

    *app->player = cp->player;
    app->player->held = 0;
    app->player->buffer = 0;
    app->cam_y = cp->cam_y;
    app->cam_goal = cp->cam_goal;
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        app->lvl->objs[i]->used = cp->used[i];
    app->level_time = cp->time;
    sync_music(app);
}

static void physics_step(t_app *app)
{
    t_player *p = app->player;

    if (p->dead)
    {
        p->prev_x = p->x;
        p->prev_y = p->y;
        p->prev_angle = p->angle;
        if (--p->dead == 0)
            respawn(app);
        return ;
    }
    int was_ground = p->on_ground;

    app->level_time += PHYSICS_DT;
    move_forward(p, screen_pos_x(p->speed) * PHYSICS_DT);
    update_physics(p);
    read_jump(p);
    check_collisions(p, app->lvl);
    // poussiere a l'atterrissage
    if (!was_ground && p->on_ground && !p->dead)
        particles_burst((Vector2){center(p).x, p->y + (p->grav > 0
                ? p->size : 0)}, WHITE, 8, 180, 0.25f);
    if (p->dead)
    {
        particles_burst(center(p), YELLOW, 45, 520, 0.6f);
        particles_burst(center(p), WHITE, 25, 320, 0.5f);
        // la musique se coupe a la mort et reprend au bon endroit
        music_stop();
        // on laisse le temps de voir le nouveau record
        if (record(app, percent(app, p->x)))
            p->dead = PHYSICS_HZ * 3 / 2;
    }
    update_rotation(p);
    check_player_input(p);
    if (!p->dead && p->x > app->end_x)
    {
        record(app, 100);
        app->done = 1;
        const Color party[] = {YELLOW, PINK, SKYBLUE, GREEN, ORANGE};
        for (int i = 0; i < 5; i++)
            particles_burst(center(p), party[i], 40, 750, 1.6f);
        music_stop();
    }
}

static void set_pause(t_app *app, int paused)
{
    app->paused = paused;
    music_pause(paused);
}

static void centered(const char *text, int y, int size, Color color)
{
    text_draw(text, (SCREEN_X - text_width(text, size)) / 2, y, size, color);
}

static void leave_play(t_app *app)
{
    clear_checkpoints(app);
    app->screen = app->back;
}

static int menu_button(t_app *app, int y, const char *label)
{
    return (button(app, BTN_LEVEL, (Rectangle){440, y, 400, 62}, label));
}

static void pause_menu(t_app *app)
{
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.65f));
    draw_deco(&app->assets);
    centered(app->done ? "Niveau termin\u00e9 !" : "Pause", 80, 60, YELLOW_UI);
    if (app->startpos)
        centered("Startpos : aucun record enregistr\u00e9", 170, 26, ORANGE);
    else if (saved_run(app))
        centered(TextFormat("Essais : %d    Record : %d%%    Practice : %d%%",
                app->stats.attempts, app->stats.best, app->stats.practice),
            170, 26, RAYWHITE);
    else
        centered("Test depuis l'\u00e9diteur : rien n'est enregistr\u00e9",
            170, 24, RAYWHITE);
    if (menu_button(app, 230, app->done ? "rejouer" : "reprendre"))
    {
        if (app->done)
            restart(app);
        else
            set_pause(app, 0);
    }
    else if (menu_button(app, 308,
            app->practice ? "mode normal" : "mode practice"))
    {
        app->practice = !app->practice;
        restart(app);
    }
    else if (!app->done && menu_button(app, 386, "recommencer"))
        restart(app);
    else if (flop_button((Rectangle){440, 464, 400, 62}, "quitter", FLOP_RED,
            1) == 1
        || (app->done && IsKeyPressed(KEY_ESCAPE)))
        leave_play(app);
}

static void draw_checkpoints(t_app *app)
{
    for (int i = 0; i < app->nb_cps; i++)
    {
        t_player *p = &app->cps[i].player;
        Vector2 c = {p->x + p->size / 2, p->y + p->size / 2};

        DrawPoly(c, 4, 16, 0, Fade(GREEN, 0.85f));
        DrawPolyLinesEx(c, 4, 16, 0, 3, RAYWHITE);
    }
}

static void hud(t_app *app, double player_x)
{
    int value = app->done ? 100 : percent(app, player_x);

    DrawRectangle(390, 16, 500, 14, Fade(BLACK, 0.5f));
    DrawRectangle(392, 18, 496 * value / 100, 10,
        app->practice ? GREEN : YELLOW_UI);
    text_draw(TextFormat("%d%%", value), 902, 8, 26, RAYWHITE);
    text_draw(TextFormat("Essai %d", app->attempt), 20, 36, 28, RAYWHITE);
    if (app->practice)
    {
        DrawRectangle(360, 36, 560, 30, Fade(BLACK, 0.65f));
        centered("Practice    C : poser un checkpoint    X : retirer",
            40, 20, GREEN);
    }
}

void play_screen(t_app *app)
{
    t_player *p = app->player;
    double frame_time = GetFrameTime();

    if (app->skip_frame)
    {
        frame_time = 0;
        app->skip_frame = 0;
    }
    if (IsKeyPressed(KEY_ESCAPE) && !app->done)
        set_pause(app, !app->paused);
    if (!app->paused && !app->done)
    {
        if (app->practice && !p->dead && action_pressed(ACT_CHECKPOINT))
            place_checkpoint(app);
        if (app->practice && app->nb_cps && action_pressed(ACT_UNCHECKPOINT))
            free(app->cps[--app->nb_cps].used);
        app->accumulator += frame_time > 0.25 ? 0.25 : frame_time;
        while (app->accumulator >= PHYSICS_DT && !app->done
            && !app->skip_frame)
        {
            physics_step(app);
            app->accumulator -= PHYSICS_DT;
        }
        if (app->accumulator < 0)     // restart() l'a remis a zero
            app->accumulator = 0;
    }
    if (!app->paused)
    {
        if (!app->done)
            player_particles(p, frame_time);
        particles_update(frame_time);
    }
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    double alpha = app->accumulator / PHYSICS_DT;
    double player_x = p->prev_x + (p->x - p->prev_x) * alpha;
    double player_y = p->prev_y + (p->y - p->prev_y) * alpha;
    Camera2D camera = play_camera(app, player_x, player_y,
            app->paused ? 0 : frame_time);

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    draw_background(app, player_x);
    BeginMode2D(camera);
    draw_bounds(app, player_x);
    draw_objs(app->lvl, &app->assets, 0);
    draw_checkpoints(app);
    if (!p->dead)     // il a explose
        draw_player(p, &app->assets, alpha);
    particles_draw();
    if (app->hitboxes)
        draw_hitboxes(p, app->lvl, alpha);
    EndMode2D();
    DrawFPS(10, 10);
    hud(app, player_x);
    // a la fin du niveau, le record s'affiche seul avant le menu
    if (app->new_best && GetTime() - app->best_time > 1.5)
        app->new_best = 0;
    if (app->paused || (app->done && !app->new_best))
        pause_menu(app);
    else if (app->new_best)
        draw_new_best(app->new_best, GetTime() - app->best_time, 260);
}
