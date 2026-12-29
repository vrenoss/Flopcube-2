#ifndef OBJ_H
#define OBJ_H

#include "raylib.h"
#include "assets.h"

typedef enum e_type
{
    OBJ_SPIKE,
    OBJ_SLAB,
    OBJ_SPIKE_SMALL,
    OBJ_BLOCK1,
    OBJ_BLOCK2,
    OBJ_BLOCK3,
    OBJ_BLOCK4,
    OBJ_BLOCK5,
    OBJ_BLOCK6,
    OBJ_BLOCK7,
    OBJ_BLOCK8,
    OBJ_COUNT
} t_type;

typedef struct s_obj
{
    double x;
    double y;
    double w;
    double h;
    t_type type;
    int rot;
    int selected;
} t_obj;

typedef struct s_def
{
    const char  *name;
    int         deadly;
    Rectangle   img;
    Rectangle   hit;
    t_tex tex;
} t_def;

const t_def *obj_def(t_type type);
Rectangle   obj_rect(double x, double y, double size, Rectangle part, int rot);
void        draw_obj(t_type type, int rot, double x, double y, double size,
                t_assets *assets);
t_obj       *create_obj(double x, double y, double size, t_type type, int rot);

#endif
