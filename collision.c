#include "effects.h"
#include <math.h>
#include "slope.h"
#include "collision.h"
#include "raylib.h"

static Rectangle player_red(t_player *p)
{
    double in = player_inset(p);

    return (Rectangle){p->x + in, p->y + in,
        p->size - 2 * in, p->size - 2 * in};
}

static Rectangle player_blue(t_player *p)
{
    float s;
    float margin;

    if (p->mode == MODE_WAVE)
        s = p->size * 0.1f;
    else
        s = p->size * BLUE_RATIO;

    margin = (p->size - s) / 2;

    return (Rectangle){p->x + margin, p->y + margin, s, s};
}

static Rectangle obj_box(t_obj *o)
{
    return obj_hit_rect(o->type, o->x, o->y, o->w, o->rot);
}

static void use_pad_or_orb(t_player *p, t_kind kind)
{
    int ball = p->mode == MODE_BALL;
    // l'ufo a les memes valeurs que le ship
    int ship = p->mode == MODE_SHIP || p->mode == MODE_UFO;

    if (kind >= KIND_ORB_RED && kind <= KIND_PAD_PURPLE)
    {
        double power = kind == KIND_ORB_RED ? 1.28 : kind == KIND_ORB_PURPLE ? .72 :
            kind == KIND_PAD_RED ? 1.72 : .96;
        player_boost(p, power * (ball ? .7 : ship ? .72 : 1));
    }
    else if (kind == KIND_ORB_GREEN)
    {
        p->grav = -p->grav;
        player_boost(p, ball ? BALL_ORB_YELLOW
            : ship ? SHIP_BOOST_RATIO : ORB_YELLOW_RATIO);
    }
    else if (kind == KIND_ORB_BLACK)
        player_boost(p, -1.35);
    else if (kind == KIND_PAD_YELLOW)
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
    int orb = kind == KIND_ORB_YELLOW || kind == KIND_ORB_BLUE
        || kind == KIND_ORB_RED || kind == KIND_ORB_PURPLE
        || kind == KIND_ORB_GREEN || kind == KIND_ORB_BLACK;

    if (kind == KIND_STARTPOS)
        return ;
    // chaque objet ne marche qu'une fois ; un orb demande un clic
    if (o->used || (orb && !p->buffer))
        return ;
    // la wave ignore les pads et orbs jaunes
    if (p->mode == MODE_WAVE
        && (kind == KIND_PAD_YELLOW || kind == KIND_ORB_YELLOW
            || (kind >= KIND_ORB_RED && kind <= KIND_PAD_PURPLE) || kind == KIND_ORB_BLACK))
        return ;
    o->used = 1;
    if(kind==KIND_MINI || kind==KIND_FULL){
        p->mini=kind==KIND_MINI;
        double size=p->base_size*(p->mini?.6:1);
        double dy=(p->size-size)*(p->on_ground ? (p->grav>0) : .5);
        p->y+=dy; p->prev_y+=dy; p->size=size;
        p->trail_len=0;
        return;
    }
    if(kind==KIND_PAD_BLUE){
        int target=(o->rot&1) ? ((box.x<o->x+o->w/2)?-1:1)
                              : ((box.y<o->y+o->w/2)?1:-1);
        if(p->grav==target)return;
    }
    if (orb || kind == KIND_PAD_RED || kind == KIND_PAD_PURPLE || kind == KIND_PAD_YELLOW || kind == KIND_PAD_BLUE)
        fx_trigger(kind, box, p->size);
    if (orb)
        p->buffer = 0;
    if (kind == KIND_SPEED_HALF) p->speed = SPEED_HALF;
    else if (kind >= KIND_SPEED_1 && kind <= KIND_SPEED_3)
        p->speed = kind == KIND_SPEED_1 ? SPEED_1
            : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3;
    else if (kind == KIND_PORTAL_ROBOT)
        set_mode(p, MODE_ROBOT, box.y + box.height / 2);
    else if (kind >= KIND_PORTAL_CUBE && kind <= KIND_PORTAL_UFO)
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
    int both = !ground_mode(p->mode);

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

// Une jonction existe uniquement quand deux diagonales partagent un sommet
// et que leur surface solide se trouve du meme cote.
static int joined(t_lvl *lvl, t_obj *o, Slope s, int right)
{
    Vector2 end = right ? s.right : s.left;
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *other = lvl->objs[i];
        if (other == o || obj_def(other->type)->kind != KIND_SLOPE
            || fabs(other->x - end.x) > 3 * other->w)
            continue;
        Slope n = slope_shape(obj_box(other), other->type, other->rot);
        Vector2 start = right ? n.left : n.right;
        if (n.side == s.side && fabs(end.x - start.x) < 0.02
            && fabs(end.y - start.y) < 0.02)
            return 1;
    }
    return 0;
}

// Trajectoire du centre a distance radius de la diagonale. Aux jonctions,
// le sommet commun sert de raccord arrondi lorsque les angles different.
static int slope_target(t_lvl *lvl, t_obj *o, Slope s, double cx,
    double radius, double *target)
{
    double m = s.gradient, norm = hypot(1, m);
    double shift = s.side * radius * m / (norm + 1);
    double projected = cx - s.side * radius * m / norm;
    double x = cx - shift;
    int left = 0, right = 0;

    if (x < s.left.x || projected < s.left.x || cx < s.left.x + radius)
        left = joined(lvl, o, s, 0);
    if (x >= s.right.x || projected > s.right.x || cx > s.right.x - radius)
        right = joined(lvl, o, s, 1);
    if ((!left && x < s.left.x) || (!right && x >= s.right.x))
        return 0;
    if ((left && projected < s.left.x) || (right && projected > s.right.x))
    {
        Vector2 v = projected < s.left.x ? s.left : s.right;
        double d = cx - v.x;
        if (fabs(d) >= radius)
            return 0;
        *target = v.y - s.side * sqrt(radius * radius - d * d) - radius;
    }
    else
        *target = s.left.y + (cx - s.left.x) * m
            - s.side * radius * norm - radius;
    return 1;
}

static void ride_slopes(t_player *p, t_lvl *lvl)
{
    double last = p->slope;
    double radius = p->size / 2;
    double cx = p->x + radius;
    double vx = screen_pos_x(p->speed) / 60;
    double dx = p->x - p->prev_x;
    double best = p->y, gradient = 0;
    int best_side = 0;

    p->slope = 0;
    if (p->mode == MODE_WAVE)
        return;
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        if (cx < o->x - 2 * o->w || cx > o->x + 3 * o->w
            || obj_def(o->type)->kind != KIND_SLOPE)
            continue;
        Slope s = slope_shape(obj_box(o), o->type, o->rot);
        int side = s.side;
        if (ground_mode(p->mode) && side != p->grav)
            continue;
        double target, prev;
        if (!slope_target(lvl, o, s, cx, radius, &target))
            continue;
        if (!slope_target(lvl, o, s, cx - dx, radius, &prev))
            prev = target - s.gradient * dx;
        double depth = side * (p->y - target);
        double before = side * (p->prev_y - prev);
        double tolerance = fmax(fabs(s.gradient), fabs(last)) * fabs(dx) + 0.03;
        if (before > tolerance || depth < -0.01 || depth > radius * 0.6)
            continue;
        if (depth < -0.01 && !last && fabs(p->vy) > screen_pos_y(GRAVITY) * STEP + 0.001)
            continue;
        if (side * p->vy < -0.001 && side * (p->vy - s.gradient * vx) < 0)
            continue;
        if (!best_side || (best_side == side && side * (target - best) < 0))
        {
            best = target;
            gradient = s.gradient;
            best_side = side;
        }
    }
    if (best_side)
    {
        p->y = best;
        p->vy = p->mode != MODE_SHIP && gradient * best_side > 0 ? gradient * vx : 0;
        p->slope = gradient;
        p->on_ground = p->mode != MODE_BALL || best_side == p->grav;
    }
    if (last*p->grav < 0 && !p->slope && !p->on_ground && fabs(p->vy)<screen_pos_y(GRAVITY)*STEP+.01)
    {
        double limit = jump_speed(p);
        if (p->mode == MODE_SHIP || p->mode == MODE_UFO)
            limit *= last * p->grav < 0 ? SHIP_MAX_UP : SHIP_MAX_DOWN;
        p->vy += copysign(fmin(fabs(last * vx), limit), last);
    }
}

static void collide_slope(t_player *p, Slope s, double margin)
{
    if (p->mode == MODE_WAVE)
    {
        if (slope_intersects(s, player_red(p)))
            kill_player(p);
        return ;
    }
    if (slope_intersects(s, player_blue(p)))
    {
        kill_player(p);
        return ;
    }
    // La base horizontale reste solide, y compris au plafond.
    double base = s.corner.y;
    double edge = s.side > 0 ? p->y : p->y + p->size;
    double depth = s.side * (base - edge);
    if (!p->slope && p->x < s.right.x && p->x + p->size > s.left.x
        && (!ground_mode(p->mode) || p->grav == -s.side)
        && p->vy * s.side <= 0 && depth >= -0.01 && depth <= margin)
    {
        p->y += s.side * depth;
        p->vy = 0;
        p->on_ground = p->mode != MODE_BALL || p->grav == -s.side;
    }
}

void check_collisions(t_player *p, t_lvl *lvl)
{
    double margin = p->size * (1 - BLUE_RATIO) / 2;
    double top = 0;

    ride_slopes(p, lvl);

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        // Preserve the ceiling death threshold even for distant objects.
        if (o->x > p->x + p->size + 2*o->w || o->x + 3*o->w < p->x)
        {
            if (o->y < top && obj_def(o->type)->hit.width > 0) top=o->y;
            continue;
        }
        Rectangle box = obj_box(o);

        if (box.width<=0 || box.height<=0) continue;
        if (o->y < top)
            top = o->y;
        if (obj_def(o->type)->kind == KIND_SLOPE)
        {
            collide_slope(p, slope_shape(box, o->type, o->rot), margin);
            if (p->dead)
                return ;
            continue ;
        }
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
                if(p->dead)return;
                continue;
            }
            continue ;
        }
        // la wave meurt au moindre contact avec un bloc
        if (p->mode == MODE_WAVE)
        {
            if (box.width > 0 && CheckCollisionRecs(player_blue(p), box))
            {
                kill_player(p);
                if(p->dead)return;
                continue;
            }
            continue ;
        }
        if (CheckCollisionRecs(player_blue(p), box))
        {
            kill_player(p);
            if(p->dead)return;
            continue;
        }
        if (!p->slope)
            land(p, box, margin);
    }
    // gravite inversee sans plafond : on finit par mourir dans le ciel
    if (ground_mode(p->mode) && p->grav < 0 && p->y < top - 10 * p->size)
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
        if (obj_def(o->type)->kind == KIND_SLOPE)
        {
            draw_slope(slope_shape(box, o->type, o->rot), 1, 1);
            continue ;
        }
        DrawRectangleLinesEx(box, 2,
            obj_def(o->type)->deadly ? RED : BLUE);
    }
}