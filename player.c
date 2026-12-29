#include "player.h"
#include "raylib.h"
#include "screen.h"
#include <math.h>
#include <stdlib.h>

t_player *create_player(double x, double y, double size)
{
    t_player *player = malloc(sizeof(t_player));

    player->vy = 0;
    player->x = x;
    player->prev_x = x;
    player->y = y;
    player->prev_y = y;
    player->jump_force = JUMP_FORCE;
    player->size = size;
    player->angle = 0;
    player->prev_angle = 0;
    player->on_ground = 0;
    player->dead = 0;
    return player;
}

void    draw_player(t_player *player, t_assets *assets, double alpha)
{
    double x = player->prev_x + (player->x - player->prev_x) * alpha;
    double y = player->prev_y + (player->y - player->prev_y) * alpha;
    Rectangle dst = {x, y, player->size, player->size};

    double angle = player->prev_angle
        + (player->angle - player->prev_angle) * alpha;

    draw_texture_rect(assets->player, dst, angle, BLUE);
}

void    player_jump(t_player *player)
{
    // le - GRAVITY / 2 conserve exactement l'ancienne courbe
    if (player->on_ground)
        player->vy = screen_pos_y(player->jump_force - GRAVITY / 2.0);
}

void    update_physics(t_player *player)
{
    double g = screen_pos_y(GRAVITY);

    player->prev_y = player->y;
    player->y += player->vy * STEP + g * STEP * STEP / 2;
    player->on_ground = 0;
    if (player->y >= GROUND_Y - player->size)
    {
        player->y = GROUND_Y - player->size;
        player->on_ground = 1;
        player->vy = 0;
    }
    else
    {
        player->vy += g * STEP;
        if (player->vy > screen_pos_y(MAX_FALL))
            player->vy = screen_pos_y(MAX_FALL);
    }
}

void    move_forward(t_player *player, double dist)
{
    player->prev_x = player->x;
    player->x += dist;
}

void    reset_player(t_player *player)
{
    player->x = PLAYER_SCREEN_X;
    player->y = GROUND_Y - player->size;
    player->prev_x = player->x;
    player->prev_y = player->y;
    player->vy = 0;
    player->angle = 0;
    player->prev_angle = 0;
    player->dead = 0;
    player->on_ground = 1;
}

void    update_rotation(t_player *p)
{
    p->prev_angle = p->angle;
    if (!p->on_ground)
    {
        p->angle += ROTATION_SPEED * STEP;
        return ;
    }
    double diff = round(p->angle / 90.0) * 90.0 - p->angle;

    if (diff > SNAP_SPEED * STEP)
        diff = SNAP_SPEED * STEP;
    if (diff < -SNAP_SPEED * STEP)
        diff = -SNAP_SPEED * STEP;
    p->angle += diff;
}

void    kill_player(t_player *p)
{
    p->dead = PHYSICS_HZ / 2;   // 0,5 s
    p->prev_x = p->x;
    p->prev_y = p->y;
}