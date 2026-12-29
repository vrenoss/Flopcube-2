#include "lvl.h"
#include "raylib.h"
#include <stdlib.h>

void add_obj(t_obj *obj, t_lvl *lvl)
{
    lvl->objs[lvl->nb_obj] = obj;
    lvl->nb_obj++;
}

t_lvl *create_lvl(char *name)
{
    t_lvl *lvl = malloc(sizeof(t_lvl));

    if (!lvl)
        return (NULL);

    lvl->nb_obj = 0;
    lvl->objs = malloc(1024 * sizeof *lvl->objs);
    lvl->name = name;
    return lvl;
}

void draw_objs(t_lvl *lvl, t_player *player)
{
    size_t  i = 0;

    while (i < lvl->nb_obj)
    {
        DrawRectangle(lvl->objs[i]->x - player->passed_dist, lvl->objs[i]->y, lvl->objs[i]->h, lvl->objs[i]->w, GREEN);
        i++;
    }    
}