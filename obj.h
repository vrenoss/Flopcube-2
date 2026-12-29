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
    // toujours ajouter a la fin : le numero est ecrit dans les .lvl
    OBJ_PAD_YELLOW,
    OBJ_PAD_BLUE,
    OBJ_ORB_YELLOW,
    OBJ_ORB_BLUE,
    OBJ_PORTAL_INVERT,
    OBJ_PORTAL_NORMAL,
    OBJ_PORTAL_CUBE,
    OBJ_PORTAL_SHIP,
    OBJ_PORTAL_BALL,
    OBJ_PORTAL_WAVE,
    OBJ_PORTAL_UFO,
    OBJ_STARTPOS,
    OBJ_SPEED_1,
    OBJ_SPEED_2,
    OBJ_SPEED_3,
    OBJ_COUNT
} t_type;

typedef enum e_kind
{
    KIND_SOLID, KIND_PAD_YELLOW, KIND_PAD_BLUE, KIND_ORB_YELLOW,
    KIND_ORB_BLUE, KIND_PORTAL_INVERT, KIND_PORTAL_NORMAL,
    KIND_PORTAL_CUBE, KIND_PORTAL_SHIP, KIND_PORTAL_BALL, KIND_PORTAL_WAVE,
    KIND_PORTAL_UFO, KIND_STARTPOS, KIND_SPEED_1, KIND_SPEED_2, KIND_SPEED_3
} t_kind;

typedef struct s_obj
{
    double x;
    double y;
    double w;
    double h;
    t_type type;
    int rot;
    int selected;
    int used;       // deja declenche pendant cet essai
} t_obj;

typedef struct s_def
{
    const char  *name;
    int         deadly;
    Rectangle   img;
    Rectangle   hit;
    t_tex tex;
    t_kind kind;
} t_def;

const t_def *obj_def(t_type type);
Rectangle   obj_rect(double x, double y, double size, Rectangle part, int rot);
void        draw_obj(t_type type, int rot, double x, double y, double size,
                t_assets *assets);
t_obj       *create_obj(double x, double y, double size, t_type type, int rot);

#endif
