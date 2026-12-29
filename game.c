#include "app.h"

#define PHYSICS_DT (1.0 / PHYSICS_HZ)

// les pads, orbs et portails redeviennent utilisables
static void reset_objs(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->used = 0;
}

void start_play(t_app *app, t_screen back)
{
    reset_player(app->player);
    reset_objs(app->lvl);
    app->accumulator = 0;
    app->back = back;
    app->painting = 0;
    app->screen = PLAY;
    reset_camera(app);
    music_start(app->lvl->music);
}

// vrai quand le joueur a depasse le dernier objet
static int finished(t_app *app)
{
    double end = 0;

    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        if (app->lvl->objs[i]->x > end)
            end = app->lvl->objs[i]->x;
    return (app->player->x > end + SCREEN_X / 2);
}

void play_screen(t_app *app)
{
    t_player *p = app->player;
    double frame_time = GetFrameTime();

    app->accumulator += frame_time > 0.25 ? 0.25 : frame_time;
    while (app->accumulator >= PHYSICS_DT)
    {
        if (p->dead)   // "player" au lieu de "p" dans main.c
        {
            p->prev_x = p->x;
            p->prev_y = p->y;
            p->prev_angle = p->angle;
            if (--p->dead == 0)
            {
                reset_player(p);
                reset_objs(app->lvl);
                reset_camera(app);
                music_start(app->lvl->music);
            }
            app->accumulator -= PHYSICS_DT;   // "accumulator" dans main.c
            continue ;
        }
        move_forward(p, screen_pos_x(PLAYER_SPEED) * PHYSICS_DT);
        update_physics(p);
        read_jump(p);
        check_collisions(p, app->lvl);
        // comme dans GD, la musique se coupe a la mort
        if (p->dead)
            music_stop();
        update_rotation(p);
        check_player_input(p);
        app->accumulator -= PHYSICS_DT;
    }
    double alpha = app->accumulator / PHYSICS_DT;
    double player_x = p->prev_x + (p->x - p->prev_x) * alpha;
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    double player_y = p->prev_y + (p->y - p->prev_y) * alpha;
    Camera2D camera = play_camera(app, player_x, player_y, frame_time);

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    draw_background(app, player_x);
    BeginMode2D(camera);
    draw_bounds(app, player_x);
    draw_objs(app->lvl, &app->assets, 0);
    draw_player(p, &app->assets, alpha);
    if (app->hitboxes)
        draw_hitboxes(p, app->lvl, alpha);
    EndMode2D();
    DrawFPS(10, 10);
    if (IsKeyPressed(KEY_ESCAPE) || finished(app))
        app->screen = app->back;
}
