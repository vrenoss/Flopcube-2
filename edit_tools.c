#include "edit_tools.h"
#include "screen.h"
#include <math.h>
#include <stdlib.h>

static t_obj *g_clip;
static size_t g_size;

int edit_clipboard_size(void)
{
    return (g_size);
}

// rectangle des cases selectionnees ; renvoie 0 si rien n'est selectionne
static int bounds(const t_lvl *lvl, Vector2 *min, Vector2 *max)
{
    int found = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        const t_obj *o = lvl->objs[i];

        if (!o->selected)
            continue ;
        if (!found)
            *min = *max = (Vector2){o->x, o->y};
        *min = (Vector2){fmin(min->x, o->x), fmin(min->y, o->y)};
        *max = (Vector2){fmax(max->x, o->x), fmax(max->y, o->y)};
        found = 1;
    }
    return (found);
}

void edit_select_all(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = 1;
}

void edit_copy(const t_lvl *lvl)
{
    Vector2 min;
    Vector2 max;
    t_obj *clip;

    if (!bounds(lvl, &min, &max))
        return ;
    clip = malloc(lvl->nb_obj * sizeof *clip);
    if (!clip)
        return ;
    free(g_clip);
    g_clip = clip;
    g_size = 0;
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        if (!lvl->objs[i]->selected)
            continue ;
        g_clip[g_size] = *lvl->objs[i];
        // position relative au coin bas gauche
        g_clip[g_size].x -= min.x;
        g_clip[g_size++].y -= max.y;
    }
}

void edit_paste(t_lvl *lvl, double x, double y)
{
    if (!g_size)
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = 0;
    for (size_t i = 0; i < g_size; i++)
    {
        t_obj *o = malloc(sizeof *o);

        if (!o)
            return ;
        *o = g_clip[i];
        o->x += x;
        o->y += y;
        o->selected = 1;
        add_obj(o, lvl);
    }
}

void edit_duplicate(t_lvl *lvl)
{
    Vector2 min;
    Vector2 max;

    if (!bounds(lvl, &min, &max))
        return ;
    edit_copy(lvl);
    edit_paste(lvl, max.x + screen_pos_x(100), max.y);
}

void edit_mirror(t_lvl *lvl, int vertical)
{
    Vector2 min;
    Vector2 max;

    if (!bounds(lvl, &min, &max))
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (!o->selected)
            continue ;
        if (vertical)
        {
            o->y = min.y + max.y - o->y;
            o->rot = (6 - o->rot) % 4;    // 0 <-> 2
        }
        else
        {
            o->x = min.x + max.x - o->x;
            o->rot = (4 - o->rot) % 4;    // 1 <-> 3
        }
    }
}
