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
    if (o->type == OBJ_SPIKE)
        return (Rectangle){o->x + o->w * 0.4, o->y + o->h * 0.3,
            o->w * 0.2, o->h * 0.4};
    return (Rectangle){o->x, o->y, o->w, o->h};
}

void check_collisions(t_player *p, t_lvl *lvl)
{
    double margin = p->size * (1 - BLUE_RATIO) / 2;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle box = obj_box(o);

        if (o->type == OBJ_SPIKE)
        {
            if (CheckCollisionRecs(player_red(p), box))
            {
                reset_player(p);
                return ;
            }
            continue ;
        }
        if (CheckCollisionRecs(player_blue(p), box))
        {
            reset_player(p);
            return ;
        }
        double depth = p->y + p->size - o->y;

        if (p->vy >= 0 && p->x < o->x + o->w && p->x + p->size > o->x
            && depth >= -0.01 && depth <= margin)
        {
            p->y = o->y - p->size;
            p->vy = 0;
            p->on_ground = 1;
            p->angle = p->target_angle;
        }
    }
}

void draw_hitboxes(t_player *p, t_lvl *lvl, double alpha)
{
    t_player shown = *p;

    shown.x = p->prev_x + (p->x - p->prev_x) * alpha;
    shown.y = p->prev_y + (p->y - p->prev_y) * alpha;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        DrawRectangleLinesEx(obj_box(o), 2,
            o->type == OBJ_SPIKE ? RED : BLUE);
    }
    DrawRectangleLinesEx(player_red(&shown), 2, RED);
    DrawRectangleLinesEx(player_blue(&shown), 2, BLUE);
}
