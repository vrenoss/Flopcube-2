#ifndef SLOPE_H
#define SLOPE_H
#include "obj.h"

typedef struct {
    Rectangle box;
    Vector2 left, right, corner;
    int side; // +1 : sol, -1 : plafond
    double gradient;
} Slope;

Slope slope_shape(Rectangle box, t_type type, int rot);
int slope_intersects(Slope s, Rectangle r);
void draw_slope(Slope s, float opacity, int outline);
#endif
