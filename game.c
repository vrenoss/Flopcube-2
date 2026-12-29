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
            }
            app->accumulator -= PHYSICS_DT;   // "accumulator" dans main.c
            continue ;
        }
        move_forward(p, screen_pos_x(PLAYER_SPEED) * PHYSICS_DT);
        update_physics(p);
        read_jump(p);
        check_collisions(p, app->lvl);
        update_rotation(p);
        check_player_input(p);
        app->accumulator -= PHYSICS_DT;
    }
    double alpha = app->accumulator / PHYSICS_DT;
    double player_x = p->prev_x + (p->x - p->prev_x) * alpha;

    app->zoom += GetMouseWheelMove() * 0.1f;
    app->zoom = app->zoom < 0.5f ? 0.5f : app->zoom > 2.0f ? 2.0f : app->zoom;
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    double player_y = p->prev_y + (p->y - p->prev_y) * alpha;
    // la camera monte si le joueur s'approche du haut de l'ecran
    double cam_y = player_y + (GROUND_Y - 200) / app->zoom;
    Camera2D camera = {
        .offset = {PLAYER_SCREEN_X, GROUND_Y},
        .target = {player_x, cam_y < GROUND_Y ? cam_y : GROUND_Y},
        .zoom = app->zoom
    };

    BeginMode2D(camera);
    DrawRectangle(player_x - 2 * SCREEN_X, GROUND_Y,
        4 * SCREEN_X, SCREEN_Y, YELLOW_UI);
    draw_objs(app->lvl, &app->assets, 0);
    draw_player(p, &app->assets, alpha);
    if (app->hitboxes)
        draw_hitboxes(p, app->lvl, alpha);
    EndMode2D();
    DrawFPS(10, 10);
    if (IsKeyPressed(KEY_ESCAPE) || finished(app))
        app->screen = app->back;
}
