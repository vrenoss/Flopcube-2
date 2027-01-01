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
    struct scene *scene;
    struct speed_segment *segments;
    int segment_count,segment_speed;
    double segment_size;
    int filter; // 0 = All, otherwise layer + 1
    int dirty, selected_count;
    Rectangle *trail;
    size_t trail_n,trail_cap;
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
Color scene_color(t_lvl *l,double x);
Color   level_color(const t_lvl *lvl, double x);
void    draw_visible(t_lvl *lvl, t_assets *assets, double left, double width);
void    draw_objs(t_lvl *lvl, t_assets *assets, double camera);
t_lvl   *create_lvl(char *name);
void    free_lvl(t_lvl *lvl);
t_lvl   *load_lvl(const char *path);
int     save_lvl(const t_lvl *lvl, const char *path);
unsigned long long lvl_hash(const t_lvl *lvl);

void invalidate(t_lvl *l);
void scene_free(t_lvl *l);
void scene_reset(t_lvl *l);
void scene_step(t_lvl *l,double x);
void scene_restore(t_lvl *l,int tick);
int scene_time(t_lvl *l);
t_lvl collision_view(t_lvl *l,double x,double y,double size);
t_lvl nearby(t_lvl *l,double left,double right,int visual);
double ceiling_y(t_lvl *l);
void draw_pass(t_lvl *view,t_assets *assets,int front,double time);
int editable(const t_lvl *l,const t_obj *o);
#endif