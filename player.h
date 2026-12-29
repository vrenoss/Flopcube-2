#ifndef PLAYER_H
#define PLAYER_H

#include "assets.h"
#include "screen.h"

# define JUMP_FORCE -20
# define GRAVITY 1
# define PLAYER_SPEED 50
# define PLAYER_SCREEN_X screen_pos_x(50)

typedef struct s_player
{
    double x;
    double y;
    double prev_y;
    double vy;
    double jump_force;
    double size;
    double prev_x;
} t_player;

t_player    *create_player(double x, double y, double size);
void        player_jump(t_player *player);
void        draw_player(t_player *player, t_assets *assets, double alpha);
void        check_player_input(t_player *player);
void        update_physics(t_player *player);
void        move_forward(t_player *player, double dist);

#endif