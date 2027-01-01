#include "lvl.h"
#include "raylib.h"
#include "screen.h"
#include <stdlib.h>
#include <math.h>

void add_obj(t_obj *obj, t_lvl *lvl)
{
    if(!obj)return;
    invalidate(lvl);
    if (lvl->nb_obj == lvl->capacity)
    {
        t_obj **objs = realloc(lvl->objs, 2 * lvl->capacity * sizeof *objs);

        if (!objs)
        {
            obj_free(obj);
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
    t_lvl *lvl = calloc(1,sizeof(t_lvl));

    if (!lvl)
        return (NULL);

    lvl->nb_obj = 0;
    lvl->capacity = 256;
    lvl->objs = malloc(lvl->capacity * sizeof *lvl->objs);
    if(!lvl->objs){free(lvl);return NULL;}
    lvl->name = name;
    lvl->bg = BG_DEFAULT;
    lvl->music[0] = '\0';
    lvl->music_offset = 0;
    lvl->start_speed = 0;
    lvl->start_mode = 0;
    return lvl;
}

// Position-based so practice checkpoints and StartPos restore the right tint.
Color level_color(const t_lvl *lvl, double x)
{
    double last = -1;
    Color color = lvl->bg;
    for (size_t i=0; i<lvl->nb_obj; ++i)
    {
        const t_obj *o = lvl->objs[i];
        if (o->type == OBJ_COLOR && o->x <= x && o->x >= last)
        {
            color = o->color;
            last = o->x;
        }
    }
    return color;
}

void draw_visible(t_lvl *lvl,t_assets *assets,double left,double width)
{
    for(size_t i=0;i<lvl->nb_obj;i++)
    {
        const t_obj *o=lvl->objs[i];
        if(o->type==OBJ_STARTPOS || o->type==OBJ_COLOR ||
           o->x+3*o->w<left || o->x-2*o->w>left+width) continue;
        draw_obj(o->type,o->rot,o->x,o->y,o->w,assets);
    }
}

void draw_objs(t_lvl *lvl, t_assets *assets, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        if (o->type != OBJ_STARTPOS && o->type != OBJ_COLOR)    // visible seulement dans l'editeur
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

        for(int j=1;j<group_count(o);j++)
            hash=(hash^(unsigned)group_at(o,j))*1099511628211ULL;
        int settings[]={o->z,o->layer,o->group,o->link,o->target,o->duration,
            o->dx,o->dy,o->degrees,o->pivot,o->opacity,o->ease,o->flags};
        for(int j=0;j<13;j++)if(settings[j])
            hash=(hash^(((unsigned long long)(j+1)<<32)|(unsigned)settings[j]))*1099511628211ULL;
        int scale=lround(o->w*100/screen_pos_x(100));
        if(scale%25)hash=(hash^scale)*1099511628211ULL;
        if (o->type == OBJ_COLOR || ColorToInt(o->color)!=ColorToInt(WHITE))
            hash = (hash ^ ColorToInt(o->color)) * 1099511628211ULL;
        if (fabs(o->w - screen_pos_x(100)) > .01)
            hash = (hash ^ lround(o->w * 4 / screen_pos_x(100))) * 1099511628211ULL;
        for (int k = 0; k < 4; k++)
            hash = (hash ^ (unsigned long long)values[k]) * 1099511628211ULL;
    }
    const unsigned char bg[3] = {lvl->bg.r, lvl->bg.g, lvl->bg.b};

    for (int k = 0; k < 3; k++)
        hash = (hash ^ bg[k]) * 1099511628211ULL;
    for (const char *c = lvl->music; *c; c++)
        hash = (hash ^ (unsigned char)*c) * 1099511628211ULL;
    // seulement si modifies : les anciens records restent valables
    if (lvl->music_offset > 0 || lvl->start_speed || lvl->start_mode)
    {
        const unsigned long long start[3] = {
            (unsigned long long)(lvl->music_offset * 1000 + 0.5f),
            lvl->start_speed, lvl->start_mode};

        for (int k = 0; k < 3; k++)
            hash = (hash ^ start[k]) * 1099511628211ULL;
    }
    return (hash);
}

void free_lvl(t_lvl *lvl)
{
    if (!lvl)
        return ;
    scene_free(lvl);
    for (size_t i = 0; i < lvl->nb_obj; i++)
        obj_free(lvl->objs[i]);
    free(lvl->trail);
    free(lvl->objs);
    free(lvl);
}
