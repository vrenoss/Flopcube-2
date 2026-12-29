#include "collision.h"
#include "raylib.h"

static Rectangle player_red(t_player *p)
{
    return (Rectangle){p->x, p->y, p->size, p->size};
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

static void trigger(t_player *p, t_obj *o)
{
    t_kind kind = obj_def(o->type)->kind;
    int orb = kind == KIND_ORB_YELLOW || kind == KIND_ORB_BLUE;

    // chaque objet ne marche qu'une fois ; un orb demande un clic
    if (o->used || (orb && !p->buffer))
        return ;
    o->used = 1;
    if (orb)
        p->buffer = 0;
    if (kind == KIND_PAD_YELLOW)
        player_boost(p, PAD_YELLOW_RATIO);
    else if (kind == KIND_ORB_YELLOW)
        player_boost(p, ORB_YELLOW_RATIO);
    else if (kind == KIND_PAD_BLUE)
        player_flip(p, PAD_BLUE_RATIO);
    else if (kind == KIND_ORB_BLUE)
        player_flip(p, ORB_BLUE_RATIO);
    else
        set_gravity(p, kind == KIND_PORTAL_INVERT ? -1 : 1);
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
                trigger(p, o);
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
        if (CheckCollisionRecs(player_blue(p), box))
        {
            kill_player(p);
            return ;
        }
        // on se pose sur le dessus, ou sous le bloc si la gravite est inversee
        double depth = p->grav > 0 ? p->y + p->size - box.y
            : box.y + box.height - p->y;

        if (p->vy * p->grav >= 0
            && p->x < box.x + box.width && p->x + p->size > box.x
            && depth >= -0.01 && depth <= margin)
        {
            p->y = p->grav > 0 ? box.y - p->size : box.y + box.height;
            p->vy = 0;
            p->on_ground = 1;
        }
    }
    // gravite inversee sans plafond : on finit par mourir dans le ciel
    if (p->grav < 0 && p->y < top - 10 * p->size)
        kill_player(p);
}

void draw_hitboxes(t_player *p, t_lvl *lvl, double alpha)
{
    t_player shown = *p;

    shown.x = p->prev_x + (p->x - p->prev_x) * alpha;
    shown.y = p->prev_y + (p->y - p->prev_y) * alpha;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        draw_obj_hitboxes(lvl, 0);
    }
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