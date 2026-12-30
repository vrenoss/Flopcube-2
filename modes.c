#include "player.h"
#include <math.h>

#define NO_CEILING -1e9

// hauteur de l'espace de jeu en cases, comme dans Geometry Dash
static int band_rows(t_mode mode)
{
    return (mode == MODE_BALL ? 8 : 10);
}

// sol et plafond autour d'un portail, cales sur la grille
void mode_band(t_mode mode, double center_y, double size,
    double *floor_y, double *ceil_y)
{
    int rows = band_rows(mode);
    double bottom = floor((GROUND_Y - center_y) / size - rows / 2.0 + 0.5);

    if (ground_mode(mode))
    {
        *floor_y = GROUND_Y;
        *ceil_y = NO_CEILING;
        return ;
    }
    if (bottom < 0)
        bottom = 0;
    *floor_y = GROUND_Y - bottom * size;
    *ceil_y = *floor_y - rows * size;
}

void set_mode(t_player *p, t_mode mode, double center_y)
{
    if (p->mode != mode)
    {
        p->vy /= 2;
        p->angle = 0;
        p->prev_angle = 0;
        p->trail_len = 0;
    }
    p->slope = 0;
    p->sustain = p->thrust = 0;
    p->mode = mode;
    p->on_ground = 0;
    mode_band(mode, center_y, p->base_size, &p->floor_y, &p->ceil_y);
}

// marge entre le bord du carre et la hitbox (la wave est 3 fois plus petite)
double player_inset(const t_player *p)
{
    return (p->mode == MODE_WAVE ? p->size / 3 : 0);
}

// empeche de traverser le sol et le plafond
static void clamp_bounds(t_player *p)
{
    double inset = player_inset(p);

    if (p->y + p->size - inset >= p->floor_y)
    {
        p->y = p->floor_y - p->size + inset;
        p->on_ground = p->grav > 0 || p->mode == MODE_SHIP;
        p->vy = 0;
    }
    else if (p->y + inset <= p->ceil_y)
    {
        p->y = p->ceil_y - inset;
        p->on_ground = p->grav < 0 || p->mode == MODE_SHIP;
        p->vy = 0;
    }
}

// acceleration du ship, d'apres la decompilation de GD (approximatif)
static void ship_velocity(t_player *p, double g)
{
    int falling = p->vy * p->grav > 0;
    double factor = p->held ? -1.0 : (falling ? 0.8 : 1.2);
    double boost = p->held && falling ? 0.5 : 0.4;
    double up = jump_speed(p) * SHIP_MAX_UP;
    double down = jump_speed(p) * SHIP_MAX_DOWN;
    double rel = p->vy * p->grav + g * factor * boost * STEP;

    rel = rel < -up ? -up : rel > down ? down : rel;
    p->vy = rel * p->grav;
}

// gravite plus douce que le cube ; valeurs approximatives
static void ufo_velocity(t_player *p, double g)
{
    double rel = p->vy * p->grav;
    double up = jump_speed(p) * SHIP_MAX_UP;
    double down = jump_speed(p) * SHIP_MAX_DOWN;

    rel += g * (rel > 0 ? 0.4 : 0.6) * STEP;
    rel = rel < -up ? -up : rel > down ? down : rel;
    p->vy = rel * p->grav;
}

static void add_trail(t_player *p)
{
    if (p->trail_len == TRAIL_SIZE)
    {
        for (int i = 1; i < TRAIL_SIZE; i++)
            p->trail[i - 1] = p->trail[i];
        p->trail_len--;
    }
    p->trail[p->trail_len++] = (Vector2){p->x + p->size / 2,
        p->y + p->size / 2};
}

void update_physics(t_player *p)
{
    double g = screen_pos_y(GRAVITY);
    double max = screen_pos_y(MAX_FALL);

    p->prev_y = p->y;
    p->on_ground = 0;
    if (p->mode == MODE_WAVE)
    {
        // 45 degres : aussi vite en hauteur qu'en avant, sans inertie
        double vy = (p->held ? -p->grav : p->grav)
            * screen_pos_x(p->speed) / 60.0 * (p->mini ? 2 : 1);

        if (p->trail_len == 0 || vy != p->trail_vy)
            add_trail(p);
        p->trail_vy = vy;
        p->vy = vy;
        p->y += vy * STEP;
        clamp_bounds(p);
        return ;
    }
    if (p->mode == MODE_SHIP)
    {
        ship_velocity(p, g);
        p->y += p->vy * STEP;
    }
    else if (p->mode == MODE_UFO)
    {
        ufo_velocity(p, g);
        p->y += p->vy * STEP;
    }
    else
    {
        if (p->mode == MODE_CUBE && p->sustain)
        {
            // A held jump gains a small extra height over its first 1/30 s.
            if (!p->held || p->vy*p->grav>=0) p->sustain=0;
            else {
                double height=screen_pos_y(p->mini?135.83:213.33);
                double extra=screen_pos_y(p->mini?7.67:9.97);
                double v=sqrt(2*g*height);
                double k=v-g*(PHYSICS_HZ/30)*STEP/2;
                double dv=sqrt(k*k+2*g*extra)-k;
                g-=dv/((PHYSICS_HZ/30)*STEP);
                p->sustain--;
            }
        }
        if (p->mode == MODE_ROBOT && p->thrust)
        {
            if (!p->held || p->vy * p->grav >= 0)
                p->thrust = 0;
            else
            {
                --p->thrust;
                g = 0;
            }
        }
        if (p->mode == MODE_BALL)
            g *= BALL_GRAVITY;
        p->y += p->vy * STEP + p->grav * g * STEP * STEP / 2;
        p->vy += p->grav * g * STEP;
        if (p->vy * p->grav > max)
            p->vy = p->grav * max;
    }
    clamp_bounds(p);
}

void update_rotation(t_player *p)
{
    double vx = screen_pos_x(p->speed) / 60.0;

    p->prev_angle = p->angle;
    if (p->mode == MODE_ROBOT || p->mode == MODE_UFO)
    {
        p->angle = 0;
        return ;
    }
    if (p->mode == MODE_SHIP || p->mode == MODE_WAVE)
    {
        double goal = atan2(p->slope ? p->slope * vx : p->vy, vx) * 180 / 3.14159265358979;

        p->angle += (goal - p->angle) * (p->mode == MODE_WAVE ? 0.5 : 0.08);
        return ;
    }
    if (p->mode == MODE_BALL || !p->on_ground)
    {
        p->angle += p->grav * ROTATION_SPEED * STEP;
        return ;
    }
    double tilt = atan(p->slope) * 180 / 3.14159265358979;
    double diff = round((p->angle - tilt) / 90.0) * 90.0 + tilt - p->angle;
    if (p->slope)
    {
        p->angle += diff;
        return ;
    }

    if (diff > SNAP_SPEED * STEP)
        diff = SNAP_SPEED * STEP;
    if (diff < -SNAP_SPEED * STEP)
        diff = -SNAP_SPEED * STEP;
    p->angle += diff;
}
