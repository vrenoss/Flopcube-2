#ifndef PLAYER_H
#define PLAYER_H

#include "assets.h"
#include "screen.h"

# define PLAYER_SPEED 1039
# define JUMP_FORCE -32
# define GRAVITY 2.5
# define PLAYER_SCREEN_X screen_pos_x(600)
# define MAX_FALL 32
# define ROTATION_SPEED 6.9
# define SNAP_SPEED 20
// rapports avec le saut du cube, comme dans Geometry Dash
# define ORB_YELLOW_RATIO 1.0
# define PAD_YELLOW_RATIO (16.0 / 11.18)
# define ORB_BLUE_RATIO 0.4
# define PAD_BLUE_RATIO (6.4 / 11.18)
# define PHYSICS_HZ 720
# define STEP (60.0 / PHYSICS_HZ)   // part d'une ancienne frame

typedef struct s_player
{
    double x;
    double y;
    double prev_y;
    double vy;
    double jump_force;
    double size;
    double angle;
    double prev_angle;
    double prev_x;
    int    on_ground;
    int    dead;
    int    grav;        // 1 : normale, -1 : inversee
    int    held;        // saut maintenu au pas precedent
    int    buffer;      // clic pas encore utilise (pour les orbs)

} t_player;

t_player    *create_player(double x, double y, double size);
void        kill_player(t_player *player);
void        player_jump(t_player *player);
void        player_boost(t_player *player, double ratio);
void        player_flip(t_player *player, double ratio);
void        set_gravity(t_player *player, int grav);
void        read_jump(t_player *player);
void        draw_player(t_player *player, t_assets *assets, double alpha);
void        check_player_input(t_player *player);
void        update_physics(t_player *player);
void        move_forward(t_player *player, double dist);
void        update_rotation(t_player *player);
void        reset_player(t_player *player);

#endif