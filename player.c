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
    player->grav = 1;
    player->held = 0;
    player->buffer = 0;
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

// vitesse d'un saut normal
static double jump_speed(t_player *p)
{
    // le - GRAVITY / 2 conserve exactement l'ancienne courbe
    return -screen_pos_y(p->jump_force - GRAVITY / 2.0);
}

// orb et pad jaunes : on repart a l'oppose de la gravite
void    player_boost(t_player *p, double ratio)
{
    p->vy = -p->grav * jump_speed(p) * ratio;
    p->on_ground = 0;
}

// orb et pad bleus : la gravite s'inverse et on part dans le nouveau sens
void    player_flip(t_player *p, double ratio)
{
    p->grav = -p->grav;
    p->vy = p->grav * jump_speed(p) * ratio;
    p->on_ground = 0;
}

// portails : comme dans GD, la vitesse est divisee par deux
void    set_gravity(t_player *p, int grav)
{
    if (p->grav == grav)
        return ;
    p->grav = grav;
    p->vy /= 2;
    p->on_ground = 0;
}

void    player_jump(t_player *player)
{
    if (!player->on_ground)
        return ;
    player_boost(player, 1.0);
    // un saut depuis le sol utilise le clic
    player->buffer = 0;
}

void    update_physics(t_player *player)
{
    double g = player->grav * screen_pos_y(GRAVITY);
    double max = screen_pos_y(MAX_FALL);

    player->prev_y = player->y;
    player->y += player->vy * STEP + g * STEP * STEP / 2;
    player->on_ground = 0;
    if (player->y >= GROUND_Y - player->size)
    {
        player->y = GROUND_Y - player->size;
        player->on_ground = player->grav > 0;
        player->vy = 0;
    }
    else
    {
        player->vy += g * STEP;
        if (player->vy * player->grav > max)
            player->vy = player->grav * max;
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
    player->grav = 1;
    player->held = 0;
    player->buffer = 0;
}

void    update_rotation(t_player *p)
{
    p->prev_angle = p->angle;
    if (!p->on_ground)
    {
        p->angle += p->grav * ROTATION_SPEED * STEP;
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