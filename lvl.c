#include "lvl.h"
#include "raylib.h"
#include "screen.h"
#include <stdlib.h>

void add_obj(t_obj *obj, t_lvl *lvl)
{
    if (lvl->nb_obj == lvl->capacity)
    {
        t_obj **objs = realloc(lvl->objs, 2 * lvl->capacity * sizeof *objs);

        if (!objs)
        {
            free(obj);
            return ;
        }
        lvl->objs = objs;
        lvl->capacity *= 2;
    }
    lvl->objs[lvl->nb_obj] = obj;
    lvl->nb_obj++;
}

t_lvl *create_lvl(char *name)
{
    t_lvl *lvl = malloc(sizeof(t_lvl));

    if (!lvl)
        return (NULL);

    lvl->nb_obj = 0;
    lvl->capacity = 256;
    lvl->objs = malloc(lvl->capacity * sizeof *lvl->objs);
    lvl->name = name;
    return lvl;
}

void draw_objs(t_lvl *lvl, t_assets *assets, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle dst = {o->x - camera, o->y, o->w, o->h};

        if (o->type == OBJ_SPIKE)
            draw_texture_rect(assets->spike, dst, 0.0f, RED);
        else
            draw_texture_rect(assets->block, dst, 0.0f, GREEN);
    }
}

void free_lvl(t_lvl *lvl)
{
    if (!lvl)
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        free(lvl->objs[i]);
    free(lvl->objs);
    free(lvl);
}
