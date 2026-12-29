#include "obj.h"
#include <stdlib.h>

t_obj *create_obj(double x, double y, double w, double h)
{
    t_obj *obj = malloc(sizeof(t_obj));

    obj->x = x;
    obj->y = y;
    obj->w = w;
    obj->h = h;
    obj->type = OBJ_BLOCK;
    return obj;
}

t_obj *create_spike(double x, double y, double size)
{
    t_obj *obj = create_obj(x, y, size, size);

    obj->type = OBJ_SPIKE;
    return obj;
}