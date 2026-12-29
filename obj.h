#ifndef OBJ_H
#define OBJ_H

typedef enum e_type
{
    OBJ_BLOCK,
    OBJ_SPIKE
} t_type;

typedef struct s_obj
{
    double x;
    double y;
    double w;
    double h;
    t_type type;
} t_obj;

t_obj   *create_obj(double x, double y, double w, double h);
t_obj   *create_spike(double x, double y, double size);

#endif