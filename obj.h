#ifndef OBJ_H
#define OBJ_H

typedef struct s_obj
{
    double x;
    double y;
    double h;
    double w;
} t_obj;

t_obj   *create_obj(double x, double y, double h, double w);

#endif