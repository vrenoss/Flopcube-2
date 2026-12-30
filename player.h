#ifndef PLAYER_H
#define PLAYER_H

#include "assets.h"
#include "screen.h"

// vitesses de GD : 10,386 / 12,914 / 15,6 cases par seconde (case = 100)
# define SPEED_HALF 837.2
# define SPEED_1 1038.6
# define SPEED_2 1291.4
# define SPEED_3 1560.0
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
// ship, ball : vitesses en fraction du saut du cube
# define SHIP_MAX_UP (8.0 / 11.18)
# define SHIP_MAX_DOWN (6.4 / 11.18)
# define SHIP_BOOST_RATIO (8.0 / 11.18)
# define BALL_FLIP_RATIO 0.3
# define BALL_GRAVITY 0.6
# define BALL_ORB_YELLOW 0.7
# define BALL_ORB_BLUE 0.28
# define BALL_PAD_YELLOW (9.6 / 11.18)
# define BALL_PAD_BLUE (3.84 / 11.18)
# define UFO_CLICK_RATIO (7.0 / 11.18)
# define TRAIL_SIZE 256
# define PHYSICS_HZ 720
# define STEP (60.0 / PHYSICS_HZ)   // part d'une ancienne frame

typedef enum e_mode
{
    MODE_CUBE, MODE_SHIP, MODE_BALL, MODE_WAVE, MODE_UFO, MODE_ROBOT
} t_mode;

static inline int ground_mode(t_mode m){ return m == MODE_CUBE || m == MODE_ROBOT; }

typedef struct s_player
{
    double x;
    double y;
    double prev_y;
    double vy;
    double jump_force;
    double size, base_size;
    int thrust, sustain;
    int mini, noclip, contact;
    double angle;
    double prev_angle;
    double prev_x;
    double slope; // dy/dx pendant le contact
    int    on_ground;
    int    dead;
    int    grav;        // 1 : normale, -1 : inversee
    int    held;        // saut maintenu au pas precedent
    int    buffer;      // clic pas encore utilise
    double speed;       // SPEED_1, SPEED_2 ou SPEED_3
    t_mode mode;
    double floor_y;     // limites du mode de jeu
    double ceil_y;
    Vector2 trail[TRAIL_SIZE];  // coins de la trainee de la wave
    int    trail_len;
    double trail_vy;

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
double      jump_speed(const t_player *player);
double      player_inset(const t_player *player);
void        set_mode(t_player *player, t_mode mode, double center_y);
void        mode_band(t_mode mode, double center_y, double size,
                double *floor_y, double *ceil_y);
void        reset_player(t_player *player);

#endif