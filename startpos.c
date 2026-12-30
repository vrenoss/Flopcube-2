#include "startpos.h"
#include <stdlib.h>

double speed_value(int index)
{
    return (index == 3 ? SPEED_HALF : index == 2 ? SPEED_3 : index == 1 ? SPEED_2 : SPEED_1);
}

typedef struct s_event
{
    double          x;      // x du joueur quand il touche le portail
    double          center; // milieu du portail, pour le sol et le plafond
    t_kind          kind;
} t_event;

t_obj *find_startpos(const t_lvl *lvl)
{
    t_obj *found = NULL;

    for (size_t i = 0; i < lvl->nb_obj; i++)
        if (lvl->objs[i]->type == OBJ_STARTPOS
            && (!found || lvl->objs[i]->x > found->x))
            found = lvl->objs[i];
    return (found);
}

static int by_x(const void *a, const void *b)
{
    double d = ((const t_event *)a)->x - ((const t_event *)b)->x;

    return ((d > 0) - (d < 0));
}

// On rejoue les portails dans l'ordre, en supposant qu'ils sont tous pris :
// le temps est la somme de chaque distance divisee par sa vitesse.
double apply_startpos(t_player *p, const t_lvl *lvl, const t_obj *start)
{
    t_event *events = malloc((lvl->nb_obj + 1) * sizeof *events);
    size_t count = 0;
    double x = p->x;
    double time = 0;

    if (!events)
        return (0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        const t_def *d = obj_def(o->type);
        Rectangle box = obj_hit_rect(o->type, o->x, o->y, o->w, o->rot);

        if (d->kind==KIND_PORTAL_ROBOT || d->kind==KIND_MINI || d->kind==KIND_FULL || (d->kind >= KIND_PORTAL_INVERT && d->kind <= KIND_PORTAL_UFO)
            || (d->kind == KIND_SPEED_HALF || (d->kind >= KIND_SPEED_1 && d->kind <= KIND_SPEED_3)))
            events[count++] = (t_event){box.x - p->size,
                box.y + box.height / 2, d->kind};
    }
    qsort(events, count, sizeof *events, by_x);
    for (size_t i = 0; i < count && events[i].x <= start->x; i++)
    {
        t_kind kind = events[i].kind;

        if (events[i].x > x)
        {
            time += (events[i].x - x) / screen_pos_x(p->speed);
            x = events[i].x;
        }
        if(kind==KIND_MINI || kind==KIND_FULL){p->mini=kind==KIND_MINI;p->size=p->base_size*(p->mini?.6:1);}
        else if (kind == KIND_PORTAL_ROBOT) set_mode(p,MODE_ROBOT,0);
        else if (kind >= KIND_SPEED_1)
            p->speed = kind == KIND_SPEED_HALF ? SPEED_HALF : kind == KIND_SPEED_1 ? SPEED_1
                : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3;
        else if (kind >= KIND_PORTAL_CUBE)
            set_mode(p, MODE_CUBE + (kind - KIND_PORTAL_CUBE),
                events[i].center);
        else
            p->grav = kind == KIND_PORTAL_INVERT ? -1 : 1;
    }
    free(events);
    if (start->x > x)
        time += (start->x - x) / screen_pos_x(p->speed);
    p->x = start->x;
    p->y = start->y + start->h - p->size;
    p->prev_x = p->x;
    p->prev_y = p->y;
    p->vy = 0;
    p->on_ground = 0;
    return (time);
}

// avance de portail de vitesse en portail de vitesse jusqu'au temps voulu
double x_at_time(const t_lvl *lvl, double size, double time)
{
    double x = PLAYER_SCREEN_X;
    double speed = speed_value(lvl->start_speed);

    while (1)
    {
        const t_obj *next = NULL;
        double at = 0;

        for (size_t i = 0; i < lvl->nb_obj; i++)
        {
            const t_obj *o = lvl->objs[i];
            const t_def *d = obj_def(o->type);
            double hit = obj_hit_rect(o->type, o->x, o->y, o->w, o->rot).x - size;

            if ((d->kind == KIND_SPEED_HALF || (d->kind >= KIND_SPEED_1 && d->kind <= KIND_SPEED_3)) && hit > x && (!next || hit < at))
            {
                next = o;
                at = hit;
            }
        }
        if (!next || (at - x) / screen_pos_x(speed) >= time)
            return (x + time * screen_pos_x(speed));
        time -= (at - x) / screen_pos_x(speed);
        x = at;
        t_kind kind = obj_def(next->type)->kind;

        speed = kind == KIND_SPEED_HALF ? SPEED_HALF : kind == KIND_SPEED_1 ? SPEED_1
            : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3;
    }
}

// inverse de x_at_time, par dichotomie (x augmente toujours avec le temps)
double time_at_x(const t_lvl *lvl, double size, double x)
{
    double low = 0;
    double high = (x - PLAYER_SCREEN_X) / screen_pos_x(SPEED_HALF);

    if (high <= 0)
        return (0);
    for (int i = 0; i < 40; i++)
    {
        double mid = (low + high) / 2;

        if (x_at_time(lvl, size, mid) < x)
            low = mid;
        else
            high = mid;
    }
    return (low);
}
