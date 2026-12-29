#ifndef LVL_H
#define LVL_H

#include "obj.h"
#include "assets.h"
#include <stddef.h>

typedef struct s_lvl
{
    t_obj   **objs;
    size_t  nb_obj;
    size_t  capacity;
    char    *name;
} t_lvl;

void    add_obj(t_obj *obj, t_lvl *lvl);
void    draw_objs(t_lvl *lvl, t_assets *assets, double camera);
t_lvl   *create_lvl(char *name);
void    free_lvl(t_lvl *lvl);
t_lvl   *load_lvl(const char *path);
int     save_lvl(const t_lvl *lvl, const char *path);

#endif