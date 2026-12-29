#include "startpos.h"
#include <stdlib.h>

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
        Rectangle box = obj_rect(o->x, o->y, o->w, d->hit, o->rot);

        if ((d->kind >= KIND_PORTAL_INVERT && d->kind <= KIND_PORTAL_UFO)
            || d->kind >= KIND_SPEED_1)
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
        if (kind >= KIND_SPEED_1)
            p->speed = kind == KIND_SPEED_1 ? SPEED_1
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
    p->y = start->y;
    p->prev_x = p->x;
    p->prev_y = p->y;
    p->vy = 0;
    p->on_ground = 0;
    return (time);
}

static double portal_speed(t_kind kind)
{
    return (screen_pos_x(kind == KIND_SPEED_1 ? SPEED_1
            : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3));
}

// avance de portail en portail jusqu'a la position ou l'instant demande ;
// renvoie l'instant si by_time vaut 0, sinon la position
static double walk(const t_lvl *lvl, double size, double target, int by_time)
{
    t_event *events = malloc((lvl->nb_obj + 1) * sizeof *events);
    size_t count = 0;
    double x = PLAYER_SCREEN_X;
    double time = 0;
    double speed = screen_pos_x(SPEED_1);

    if (!events)
        return (by_time ? x : 0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        const t_def *d = obj_def(o->type);

        if (d->kind >= KIND_SPEED_1)
            events[count++] = (t_event){
                obj_rect(o->x, o->y, o->w, d->hit, o->rot).x - size,
                0, d->kind};
    }
    qsort(events, count, sizeof *events, by_x);
    for (size_t i = 0; i < count; i++)
    {
        double next = events[i].x > x ? events[i].x : x;
        double arrival = time + (next - x) / speed;

        if (by_time ? arrival > target : next > target)
            break ;
        x = next;
        time = arrival;
        speed = portal_speed(events[i].kind);
    }
    free(events);
    if (by_time)
        return (x + (target - time) * speed);
    return (time + (target - x) / speed);
}

double level_time_at(const t_lvl *lvl, double size, double x)
{
    return (walk(lvl, size, x, 0));
}

double level_x_at(const t_lvl *lvl, double size, double time)
{
    return (walk(lvl, size, time, 1));
}
