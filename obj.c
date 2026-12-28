#include "obj.h"
#include <stdlib.h>

t_obj *create_obj(double x, double y, double h, double w)
{
    t_obj *obj = malloc(sizeof(t_obj));

    obj->x = x;
    obj->y = y;
    obj->h = h;
    obj->w = w;
    return obj;
}