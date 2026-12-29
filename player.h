#ifndef PLAYER_H
#define PLAYER_H

# define JUMP_FORCE -20
# define GRAVITY 1

typedef struct s_player
{
    double x;
    double y;
    double prev_y;
    double vy;
    double jump_force;
    double size;
    double passed_dist;
} t_player;

t_player    *create_player(double x, double y, double size);
void        player_jump(t_player *player);
void        draw_player(t_player *player, double alpha);
void        check_player_input(t_player *player);
void        update_physics(t_player *player);
void        move_forward(t_player *player, double dist);

#endif