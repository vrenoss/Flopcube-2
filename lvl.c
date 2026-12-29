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

void draw_objs(t_lvl *lvl, t_assets *assets, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle dst = {o->x - camera, o->y, o->w, o->h};

        draw_texture_rect(assets->block, dst, 0.0f, GREEN);
    }
}