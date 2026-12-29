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

void check_collisions(t_player *p, t_lvl *lvl)
{
    double margin = p->size * (1 - BLUE_RATIO) / 2;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle box = obj_box(o);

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
        double depth = p->y + p->size - box.y;

        if (p->vy >= 0 && p->x < box.x + box.width && p->x + p->size > box.x
            && depth >= -0.01 && depth <= margin)
        {
            p->y = box.y - p->size;
            p->vy = 0;
            p->on_ground = 1;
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