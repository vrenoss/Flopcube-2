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
    lvl->bg = BG_DEFAULT;
    lvl->music[0] = '\0';
    return lvl;
}

void draw_objs(t_lvl *lvl, t_assets *assets, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        if (o->type != OBJ_STARTPOS)    // visible seulement dans l'editeur
            draw_obj(o->type, o->rot, o->x - camera, o->y, o->w, assets);
    }
}

// empreinte du contenu, pour savoir s'il a change depuis la sauvegarde
unsigned long long lvl_hash(const t_lvl *lvl)
{
    unsigned long long hash = 14695981039346656037ULL;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        const t_obj *o = lvl->objs[i];
        long values[4] = {(long)(o->x * 10), (long)(o->y * 10),
            o->type, o->rot};

        for (int k = 0; k < 4; k++)
            hash = (hash ^ (unsigned long long)values[k]) * 1099511628211ULL;
    }
    const unsigned char bg[3] = {lvl->bg.r, lvl->bg.g, lvl->bg.b};

    for (int k = 0; k < 3; k++)
        hash = (hash ^ bg[k]) * 1099511628211ULL;
    for (const char *c = lvl->music; *c; c++)
        hash = (hash ^ (unsigned char)*c) * 1099511628211ULL;
    return (hash);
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
