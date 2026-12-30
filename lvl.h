#ifndef LVL_H
#define LVL_H

#include "obj.h"
#include "assets.h"
#include "music.h"
#include <stddef.h>

// couleur de fond d'un niveau qui n'en a pas choisi
# define BG_DEFAULT CLITERAL(Color){0x1A, 0x1A, 0x2E, 0xFF}

typedef struct s_lvl
{
    t_obj   **objs;
    size_t  nb_obj;
    size_t  capacity;
    char    *name;
    Color   bg;
    char    music[MUSIC_NAME];  // fichier de assets/musics, "" = aucune
    float   music_offset;       // seconde du morceau au debut du niveau
    int     start_speed;        // 0, 1, 2 = 1x, 2x, 3x
    int     start_mode;         // t_mode au depart
} t_lvl;

void    add_obj(t_obj *obj, t_lvl *lvl);
Color   level_color(const t_lvl *lvl, double x);
void    draw_visible(t_lvl *lvl, t_assets *assets, double left, double width);
void    draw_objs(t_lvl *lvl, t_assets *assets, double camera);
t_lvl   *create_lvl(char *name);
void    free_lvl(t_lvl *lvl);
t_lvl   *load_lvl(const char *path);
int     save_lvl(const t_lvl *lvl, const char *path);
unsigned long long lvl_hash(const t_lvl *lvl);

#endif