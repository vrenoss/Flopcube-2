#include "player.h"
#include "raylib.h"
#include "screen.h"
#include <stdlib.h>
#include <stdio.h>

t_player *create_player(double x, double y, double size)
{
    t_player *player = malloc(sizeof(t_player));

    player->vy = 0;
    player->x = x;
    player->y = y;
    player->prev_y = y;
    player->jump_force = JUMP_FORCE;
    player->size = size;
    player->passed_dist = 0;
    return player;
}

void    draw_player(t_player *player, double alpha)
{
    double y = player->prev_y + (player->y - player->prev_y) * alpha;

    DrawRectangle(player->x, y, player->size, player->size, BLUE);
}

void    player_jump(t_player *player)
{
    if (player->y >= GetScreenHeight() - player->size)
    {
        player->vy = screen_pos_y(player->jump_force);
        printf("%f\n", screen_pos_y(player->jump_force));
    }
}

void    update_physics(t_player *player)
{
    player->prev_y = player->y;
    player->y += player->vy;
    if (player->y > GetScreenHeight() - player->size)
    {
        player->y = GetScreenHeight() - player->size;
        player->vy = 0;
    }
    else
        player->vy += screen_pos_y(GRAVITY);
}

void    move_forward(t_player *player, double dist)
{
    player->passed_dist += dist;
}