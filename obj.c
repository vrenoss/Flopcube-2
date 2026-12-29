#include "obj.h"
#include <stdlib.h>

// img et hit : x, y, largeur, hauteur en fraction d'une case
static const t_def g_defs[OBJ_COUNT] = {
    [OBJ_BLOCK1] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK1},
    [OBJ_BLOCK2] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK2},
    [OBJ_BLOCK3] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK3},
    [OBJ_BLOCK4] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK4},
    [OBJ_BLOCK5] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK5},
    [OBJ_BLOCK6] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK6},
    [OBJ_BLOCK7] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 0, 0}, TEX_BLOCK7},
    [OBJ_BLOCK8] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK8},
    [OBJ_SPIKE] = {"pique", 1, {0, 0, 1, 1}, {0.4, 0.3, 0.2, 0.4}, TEX_SPIKE},
    [OBJ_SLAB] = {"demi-bloc", 0, {0, 0, 1, 1}, {0, 0.5, 1, 0.5}, TEX_SLAB},
};

const t_def *obj_def(t_type type)
{
    return &g_defs[type];
}

// place une partie (en fractions de case) dans la case, apres rotation
Rectangle obj_rect(double x, double y, double size, Rectangle part, int rot)
{
    for (int i = 0; i < rot; i++)
        part = (Rectangle){1 - part.y - part.height, part.x,
            part.height, part.width};
    return (Rectangle){x + part.x * size, y + part.y * size,
        part.width * size, part.height * size};
}

void draw_obj(t_type type, int rot, double x, double y, double size,
    t_assets *assets)
{
    const t_def *d = obj_def(type);
    Rectangle r = obj_rect(x, y, size, d->img, rot);
    // meme centre, mais taille d'avant rotation : la texture tourne ensuite
    double w = d->img.width * size;
    double h = d->img.height * size;
    Rectangle dst = {r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h};

    draw_texture_rect(assets->objs[d->tex], dst,
        rot * 90.0f, d->deadly ? RED : GREEN);
}

t_obj *create_obj(double x, double y, double size, t_type type, int rot)
{
    t_obj *obj = malloc(sizeof(t_obj));

    if (!obj)
        return NULL;
    obj->x = x;
    obj->y = y;
    obj->w = size;
    obj->h = size;
    obj->type = type;
    obj->rot = rot;
    obj->selected = 0;
    return obj;
}
