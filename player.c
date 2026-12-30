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
    player->base_size = player->size = size;
    player->mini = player->noclip = player->contact = 0;
    player->slope = 0;
    player->angle = 0;
    player->prev_angle = 0;
    player->on_ground = 0;
    player->dead = 0;
    player->grav = 1;
    player->sustain = player->thrust = 0;
    player->held = 0;
    player->buffer = 0;
    player->speed = SPEED_1;
    player->mode = MODE_CUBE;
    player->floor_y = GROUND_Y;
    player->ceil_y = -1e9;
    player->trail_len = 0;
    player->trail_vy = 0;
    return player;
}

static void draw_trail(t_player *p, Vector2 head)
{
    for (int i = 0; i < p->trail_len; i++)
    {
        Vector2 end = i + 1 < p->trail_len ? p->trail[i + 1] : head;

        DrawLineEx(p->trail[i], end, p->size / 5, Fade(SKYBLUE, 0.8f));
    }
}

// garde les proportions de l'image, retournee si la gravite est inversee
static void draw_ship(Texture2D tex, Vector2 center, float size, float angle,
    int grav)
{
    float w = size * 1.3f;
    float h = w * tex.height / tex.width;
    Rectangle src = {0, 0, tex.width, tex.height * grav};

    DrawTexturePro(tex, src, (Rectangle){center.x, center.y, w, h},
        (Vector2){w / 2, h / 2}, angle, WHITE);
}

// le cube dans la soucoupe ; tout se retourne avec la gravite
static void draw_ufo(t_player *p, t_assets *assets, Vector2 c)
{
    float s = p->size;
    float side = s * 0.56f;
    float base = c.y + p->grav * s * 0.22f;

    DrawTexturePro(assets->player, (Rectangle){0, 0, assets->player.width,
        assets->player.height * p->grav},
        (Rectangle){c.x - side / 2, c.y - p->grav * s * 0.2f - side / 2,
        side, side}, (Vector2){0, 0}, 0, WHITE);
    if (assets->ufo.id)
        draw_ship(assets->ufo, (Vector2){c.x, base}, s, 0, p->grav);
    else
    {
        DrawEllipse(c.x, base, s * 0.65f, s * 0.2f, ORANGE);
        DrawEllipseLines(c.x, base, s * 0.65f, s * 0.2f, RAYWHITE);
    }
}

void    draw_player(t_player *p, t_assets *assets, double alpha)
{
    double x = p->prev_x + (p->x - p->prev_x) * alpha;
    double y = p->prev_y + (p->y - p->prev_y) * alpha;
    double angle = p->prev_angle + (p->angle - p->prev_angle) * alpha;
    float s = p->size;
    Vector2 c = {x + s / 2, y + s / 2};

    if (p->mode == MODE_ROBOT)
    {
        float nozzle = x - .09f*s, base = c.y + p->grav*.29f*s;
        DrawRectangle(x-.24*s,c.y-.32*s,.36*s,.64*s,BLACK);
        DrawRectangle(x-.18*s,c.y-.26*s,.24*s,.52*s,DARKGRAY);
        DrawRectangle(x-.21*s,c.y-.09*s,.27*s,.18*s,SKYBLUE);
        if (p->thrust && p->held)
        {
            float jet = p->grav*s*(.68f+.11f*sinf(p->x*.22f));
            DrawLineEx((Vector2){nozzle,base},(Vector2){nozzle,base+jet},s*.22f,ORANGE);
            DrawLineEx((Vector2){nozzle,base},(Vector2){nozzle,base+jet*.68f},s*.11f,YELLOW);
        }
    }
    if (p->mode == MODE_WAVE)
    {
        draw_trail(p, c);
        if (assets->wave.id)
            draw_texture_rect(assets->wave, (Rectangle){c.x - s * 0.38f,
                c.y - s * 0.38f, s * 0.76f, s * 0.76f}, angle, SKYBLUE);
        else
        {
            DrawPoly(c, 3, s * 0.38f, angle, SKYBLUE);
            DrawPolyLinesEx(c, 3, s * 0.38f, angle, 3, RAYWHITE);
        }
    }
    else if (p->mode == MODE_BALL && assets->ball.id)
        draw_texture_rect(assets->ball, (Rectangle){x, y, s, s}, angle, RED);
    else if (p->mode == MODE_BALL)
    {
        DrawCircleV(c, s / 2, RED);
        DrawPoly(c, 4, s * 0.34f, angle, ORANGE);
        DrawRing(c, s / 2 - 4, s / 2, 0, 360, 36, RAYWHITE);
    }
    else if (p->mode == MODE_SHIP)
    {
        float a = angle * DEG2RAD;
        float up = p->grav * s * 0.22f;
        Vector2 pilot = {c.x + sinf(a) * up, c.y - cosf(a) * up};
        Vector2 hull = {c.x - sinf(a) * up, c.y + cosf(a) * up};

        float side = s * 0.56f;

        // hauteur source negative : image retournee en gravite inversee
        DrawTexturePro(assets->player, (Rectangle){0, 0, assets->player.width,
            assets->player.height * p->grav},
            (Rectangle){pilot.x, pilot.y, side, side},
            (Vector2){side / 2, side / 2}, angle, WHITE);
        if (assets->ship.id)
            draw_ship(assets->ship, hull, s, angle, p->grav);
        else
        {
            DrawRectanglePro((Rectangle){hull.x, hull.y, s, s * 0.34f},
                (Vector2){s / 2, s * 0.17f}, angle, PINK);
            DrawPoly((Vector2){hull.x + cosf(a) * s * 0.5f,
                hull.y + sinf(a) * s * 0.5f}, 3, s * 0.22f, angle, MAGENTA);
        }
    }
    else if (p->mode == MODE_UFO)
        draw_ufo(p, assets, c);
    else
        draw_texture_rect(assets->player, (Rectangle){x, y, s, s}, angle, BLUE);
}

// vitesse d'un saut normal
double jump_speed(const t_player *p)
{
    // le - GRAVITY / 2 conserve exactement l'ancienne courbe
    return -screen_pos_y(p->jump_force - GRAVITY / 2.0) * (p->mini ? 0.83 : 1);
}

// orb et pad jaunes : on repart a l'oppose de la gravite
void    player_boost(t_player *p, double ratio)
{
    p->vy = -p->grav * jump_speed(p) * ratio;
    p->sustain = p->thrust = 0;
    p->slope = 0;
    p->on_ground = 0;
}

// orb et pad bleus : la gravite s'inverse et on part dans le nouveau sens
void    player_flip(t_player *p, double ratio)
{
    p->grav = -p->grav;
    p->vy = p->grav * jump_speed(p) * ratio;
    p->sustain = p->thrust = 0;
    p->slope = 0;
    p->on_ground = 0;
}

// portails : comme dans GD, la vitesse est divisee par deux
void    set_gravity(t_player *p, int grav)
{
    if (p->grav == grav)
        return ;
    p->grav = grav;
    p->vy /= 2;
    p->sustain = p->thrust = 0;
    p->slope = 0;
    p->on_ground = 0;
}

// le clic, selon le mode (ship et wave sont geres dans la physique)
void    player_jump(t_player *player)
{
    // l'ufo saute aussi en l'air, une fois par clic
    if (player->mode == MODE_UFO)
    {
        if (player->buffer)
            player_boost(player, UFO_CLICK_RATIO);
        player->buffer = 0;
        return ;
    }
    if (!player->on_ground)
        return ;
    if (player->mode == MODE_ROBOT && player->buffer)
    {
        // H = v*t + v*v/(2*g), with t measured in 60 Hz units.
        double height = screen_pos_y(player->mini ? 276.66 : 351.11);
        double g = screen_pos_y(GRAVITY);
        int ticks = PHYSICS_HZ / 5;
        double gt = g * ticks * STEP;
        player_boost(player, (sqrt(gt*gt+2*g*height)-gt) / jump_speed(player));
        player->thrust = ticks;
    }
    else if (player->mode == MODE_CUBE)
    {
        double uphill = fmax(0, -player->grav * player->slope);
        double height = screen_pos_y(player->mini ? 135.83 : 213.33);
        double lift = sqrt(2 * screen_pos_y(GRAVITY) * height);
        player_boost(player, hypot(lift, uphill * screen_pos_x(player->speed)/60)
            / jump_speed(player));
        player->sustain = !uphill ? PHYSICS_HZ/30 : 0;
    }
    else if (player->mode == MODE_BALL && player->buffer)
        player_flip(player, BALL_FLIP_RATIO);
    else
        return ;
    player->buffer = 0;
}

void    move_forward(t_player *player, double dist)
{
    player->prev_x = player->x;
    player->x += dist;
}

void    reset_player(t_player *player)
{
    player->size=player->base_size;
    player->mini=player->contact=player->noclip=0;
    player->x = PLAYER_SCREEN_X;
    player->y = GROUND_Y - player->size;
    player->prev_x = player->x;
    player->prev_y = player->y;
    player->vy = 0;
    player->slope = 0;
    player->angle = 0;
    player->prev_angle = 0;
    player->dead = 0;
    player->on_ground = 1;
    player->grav = 1;
    player->sustain = player->thrust = 0;
    player->held = 0;
    player->buffer = 0;
    player->speed = SPEED_1;
    player->mode = MODE_CUBE;
    player->floor_y = GROUND_Y;
    player->ceil_y = -1e9;
    player->trail_len = 0;
}

void    kill_player(t_player *p)
{
    if (p->noclip) { p->contact=1; return; }
    p->dead = PHYSICS_HZ / 2;   // 0,5 s
    p->prev_x = p->x;
    p->prev_y = p->y;
}