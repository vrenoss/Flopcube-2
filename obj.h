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
    OBJ_SLOPE, OBJ_SLOPE_LONG, OBJ_SLOPE_MIRROR,
    OBJ_SLOPE_2, OBJ_SLOPE_LONG_2,
    OBJ_ORB_GREEN, OBJ_ORB_BLACK, OBJ_MINI, OBJ_FULL,
    OBJ_ORB_RED, OBJ_ORB_PURPLE, OBJ_PAD_RED, OBJ_PAD_PURPLE, OBJ_PORTAL_ROBOT, OBJ_COLOR, OBJ_SPEED_HALF,
    OBJ_OLD_SAW, OBJ_OLD_PINK, OBJ_OLD_GOLD, OBJ_OLD_FLAT, OBJ_WHITE, OBJ_MOVE, OBJ_ALPHA, OBJ_ROTATE, OBJ_TOGGLE,
    OBJ_SAW, OBJ_SAW_PINK, OBJ_SAW_GOLD, OBJ_FLAT, OBJ_PIT, OBJ_COUNT
} t_type;

typedef enum e_kind
{
    KIND_SOLID, KIND_PAD_YELLOW, KIND_PAD_BLUE, KIND_ORB_YELLOW,
    KIND_ORB_BLUE, KIND_PORTAL_INVERT, KIND_PORTAL_NORMAL,
    KIND_PORTAL_CUBE, KIND_PORTAL_SHIP, KIND_PORTAL_BALL, KIND_PORTAL_WAVE,
    KIND_PORTAL_UFO, KIND_STARTPOS, KIND_SPEED_1, KIND_SPEED_2, KIND_SPEED_3, KIND_SLOPE,
    KIND_ORB_GREEN, KIND_ORB_BLACK, KIND_MINI, KIND_FULL,
    KIND_ORB_RED, KIND_ORB_PURPLE, KIND_PAD_RED, KIND_PAD_PURPLE, KIND_PORTAL_ROBOT, KIND_COLOR, KIND_SPEED_HALF
} t_kind;

typedef struct s_groups {
    unsigned refs, count;
    unsigned short ids[];
} GroupList;

typedef struct s_obj
{
    double x;
    double y;
    double w;
    double h;
    t_type type;
    int rot;
    Color color;
    int z, layer, group, link;
    GroupList *extra; // immutable, shared with undo and clipboard copies
    int target, duration, dx, dy, degrees, pivot, opacity, ease, flags;
    // Runtime fields, never written to .lvl
    int order, disabled;
    double angle, alpha;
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

// Orientation: rotation (bits 0-1), miroirs dans les axes de l'ecran.
#define OBJ_ROT_MASK 3
#define OBJ_FLIP_X 4
#define OBJ_FLIP_Y 8
int obj_rotate(int orientation, int turn);
Rectangle obj_hit_rect(t_type type, double x, double y, double size, int orientation);
void draw_obj_alpha(t_type type, int orientation, double x, double y,
    double size, t_assets *assets, float alpha);
const t_def *obj_def(t_type type);
Rectangle   obj_rect(double x, double y, double size, Rectangle part, int rot);
void        draw_obj(t_type type, int rot, double x, double y, double size,
                t_assets *assets);
t_obj       *create_obj(double x, double y, double size, t_type type, int rot);

void draw_instance(const t_obj *o, t_assets *assets, float fade, double time);
#define IS_SAW(t) (((t)>=OBJ_SAW && (t)<=OBJ_SAW_GOLD)||((t)>=OBJ_OLD_SAW && (t)<=OBJ_OLD_GOLD))
int group_count(const t_obj *o);
int group_at(const t_obj *o,int i);
int group_edit(t_obj *o,int id,int add);
void groups_release(t_obj *o);
void groups_retain(t_obj *o);
void obj_free(t_obj *o);
#define IS_EVENT(t) ((t)>=OBJ_MOVE && (t)<=OBJ_TOGGLE)
#define EASE_COUNT 13
#endif
