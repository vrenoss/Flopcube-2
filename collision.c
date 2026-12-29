#include "collision.h"
#include "raylib.h"
#include "particles.h"

static Rectangle player_red(t_player *p)
{
    double in = player_inset(p);

    return (Rectangle){p->x + in, p->y + in,
        p->size - 2 * in, p->size - 2 * in};
}

static Rectangle player_blue(t_player *p)
{
    float s = p->size * BLUE_RATIO;
    float margin = (p->size - s) / 2;

    return (Rectangle){p->x + margin, p->y + margin, s, s};
}

static Rectangle obj_box(t_obj *o)
{
    return obj_rect(o->x, o->y, o->w, obj_def(o->type)->hit, o->rot);
}

static void use_pad_or_orb(t_player *p, t_kind kind)
{
    int ball = p->mode == MODE_BALL;
    // l'ufo a les memes valeurs que le ship
    int ship = p->mode == MODE_SHIP || p->mode == MODE_UFO;

    if (kind == KIND_PAD_YELLOW)
        player_boost(p, ball ? BALL_PAD_YELLOW
            : ship ? SHIP_BOOST_RATIO : PAD_YELLOW_RATIO);
    else if (kind == KIND_ORB_YELLOW)
        player_boost(p, ball ? BALL_ORB_YELLOW
            : ship ? SHIP_BOOST_RATIO : ORB_YELLOW_RATIO);
    else if (kind == KIND_PAD_BLUE)
        player_flip(p, ball ? BALL_PAD_BLUE : PAD_BLUE_RATIO);
    else
        player_flip(p, ball ? BALL_ORB_BLUE : ORB_BLUE_RATIO);
}

static void trigger(t_player *p, t_obj *o, Rectangle box)
{
    t_kind kind = obj_def(o->type)->kind;
    int orb = kind == KIND_ORB_YELLOW || kind == KIND_ORB_BLUE;

    if (kind == KIND_STARTPOS)
        return ;
    // chaque objet ne marche qu'une fois ; un orb demande un clic
    if (o->used || (orb && !p->buffer))
        return ;
    // la wave ignore les pads et orbs jaunes
    if (p->mode == MODE_WAVE
        && (kind == KIND_PAD_YELLOW || kind == KIND_ORB_YELLOW))
        return ;
    o->used = 1;
    particles_burst((Vector2){box.x + box.width / 2, box.y + box.height / 2},
        kind == KIND_PAD_BLUE || kind == KIND_ORB_BLUE ? SKYBLUE
        : kind >= KIND_PORTAL_INVERT ? WHITE : YELLOW, 18, 260, 0.45f);
    if (orb)
        p->buffer = 0;
    if (kind >= KIND_SPEED_1)
        p->speed = kind == KIND_SPEED_1 ? SPEED_1
            : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3;
    else if (kind >= KIND_PORTAL_CUBE)
        set_mode(p, MODE_CUBE + (kind - KIND_PORTAL_CUBE),
            box.y + box.height / 2);
    else if (kind == KIND_PORTAL_INVERT || kind == KIND_PORTAL_NORMAL)
        set_gravity(p, kind == KIND_PORTAL_INVERT ? -1 : 1);
    else
        use_pad_or_orb(p, kind);
}

// ship et ball glissent sur les deux faces d'un bloc, le cube sur une seule
static void land(t_player *p, Rectangle box, double margin)
{
    int both = p->mode != MODE_CUBE;

    if (p->x >= box.x + box.width || p->x + p->size <= box.x)
        return ;
    double on_top = p->y + p->size - box.y;
    double under = box.y + box.height - p->y;

    if ((both || p->grav > 0) && p->vy >= 0
        && on_top >= -0.01 && on_top <= margin)
        p->y = box.y - p->size;
    else if ((both || p->grav < 0) && p->vy <= 0
        && under >= -0.01 && under <= margin)
        p->y = box.y + box.height;
    else
        return ;
    // la ball ne peut changer de gravite que sur la face ou elle pese
    if (p->mode == MODE_BALL && (p->grav > 0) != (p->y < box.y))
        p->on_ground = 0;
    else
        p->on_ground = 1;
    p->vy = 0;
}

void check_collisions(t_player *p, t_lvl *lvl)
{
    double margin = p->size * (1 - BLUE_RATIO) / 2;
    double top = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle box = obj_box(o);

        if (o->y < top)
            top = o->y;
        if (obj_def(o->type)->kind != KIND_SOLID)
        {
            if (CheckCollisionRecs(player_red(p), box))
                trigger(p, o, box);
            continue ;
        }
        if (obj_def(o->type)->deadly)
        {
            if (CheckCollisionRecs(player_red(p), box))
            {
                kill_player(p);
                return ;
            }
            continue ;
        }
        // la wave meurt au moindre contact avec un bloc
        if (p->mode == MODE_WAVE)
        {
            if (box.width > 0 && CheckCollisionRecs(player_red(p), box))
            {
                kill_player(p);
                return ;
            }
            continue ;
        }
        if (CheckCollisionRecs(player_blue(p), box))
        {
            kill_player(p);
            return ;
        }
        land(p, box, margin);
    }
    // gravite inversee sans plafond : on finit par mourir dans le ciel
    if (p->mode == MODE_CUBE && p->grav < 0 && p->y < top - 10 * p->size)
        kill_player(p);
}

void draw_hitboxes(t_player *p, t_lvl *lvl, double alpha)
{
    t_player shown = *p;

    shown.x = p->prev_x + (p->x - p->prev_x) * alpha;
    shown.y = p->prev_y + (p->y - p->prev_y) * alpha;

    draw_obj_hitboxes(lvl, 0);
    DrawRectangleLinesEx(player_red(&shown), 2, RED);
    DrawRectangleLinesEx(player_blue(&shown), 2, BLUE);
}

void draw_obj_hitboxes(t_lvl *lvl, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle box = obj_box(o);

        box.x -= camera;
        DrawRectangleLinesEx(box, 2,
            obj_def(o->type)->deadly ? RED : BLUE);
    }
}