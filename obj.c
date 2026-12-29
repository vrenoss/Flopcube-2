#include "obj.h"
#include <stdlib.h>

// img et hit : x, y, largeur, hauteur en fraction d'une case
static const t_def g_defs[OBJ_COUNT] = {
    [OBJ_BLOCK1] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK1, KIND_SOLID},
    [OBJ_BLOCK2] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK2, KIND_SOLID},
    [OBJ_BLOCK3] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK3, KIND_SOLID},
    [OBJ_BLOCK4] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK4, KIND_SOLID},
    [OBJ_BLOCK5] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK5, KIND_SOLID},
    [OBJ_BLOCK6] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK6, KIND_SOLID},
    [OBJ_BLOCK7] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 0, 0}, TEX_BLOCK7, KIND_SOLID},
    [OBJ_BLOCK8] = {"bloc", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK8, KIND_SOLID},
    [OBJ_SPIKE] = {"pique", 1, {0, 0, 1, 1}, {0.4, 0.3, 0.2, 0.4}, TEX_SPIKE, KIND_SOLID},
    [OBJ_SLAB] = {"demi-bloc", 0, {0, 0, 1, 1}, {0, 0.5, 1, 0.5}, TEX_SLAB, KIND_SOLID},
    [OBJ_PAD_YELLOW] = {"pad jaune", 0, {0, 0, 1, 1},
        {0.08, 0.87, 0.84, 0.13}, TEX_PAD_YELLOW, KIND_PAD_YELLOW},
    [OBJ_PAD_BLUE] = {"pad bleu", 0, {0, 0, 1, 1},
        {0.08, 0.87, 0.84, 0.13}, TEX_PAD_BLUE, KIND_PAD_BLUE},
    [OBJ_ORB_YELLOW] = {"orb jaune", 0, {0, 0, 1, 1},
        {-0.1, -0.1, 1.2, 1.2}, TEX_ORB_YELLOW, KIND_ORB_YELLOW},
    [OBJ_ORB_BLUE] = {"orb bleue", 0, {0, 0, 1, 1},
        {-0.1, -0.1, 1.2, 1.2}, TEX_ORB_BLUE, KIND_ORB_BLUE},
    [OBJ_PORTAL_INVERT] = {"portail inversion", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_INVERT, KIND_PORTAL_INVERT},
    [OBJ_PORTAL_NORMAL] = {"portail normal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_NORMAL, KIND_PORTAL_NORMAL},
    [OBJ_PORTAL_CUBE] = {"portail cube", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_CUBE, KIND_PORTAL_CUBE},
    [OBJ_PORTAL_SHIP] = {"portail ship", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_SHIP, KIND_PORTAL_SHIP},
    [OBJ_PORTAL_BALL] = {"portail ball", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_BALL, KIND_PORTAL_BALL},
    [OBJ_PORTAL_WAVE] = {"portail wave", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_WAVE, KIND_PORTAL_WAVE},
    [OBJ_PORTAL_UFO] = {"portail ufo", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_UFO, KIND_PORTAL_UFO},
    [OBJ_STARTPOS] = {"startpos", 0, {0, 0, 1, 1}, {0, 0, 0, 0},
        TEX_STARTPOS, KIND_STARTPOS},
    [OBJ_SPEED_1] = {"vitesse 1x", 0, {0, -1, 1, 2},
        {0.1, -1, 0.8, 2}, TEX_SPEED_1, KIND_SPEED_1},
    [OBJ_SPEED_2] = {"vitesse 2x", 0, {0, -1, 1, 2},
        {0.1, -1, 0.8, 2}, TEX_SPEED_2, KIND_SPEED_2},
    [OBJ_SPEED_3] = {"vitesse 3x", 0, {0, -1, 1, 2},
        {0.1, -1, 0.8, 2}, TEX_SPEED_3, KIND_SPEED_3},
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

    // sans portal_ufo.png : un anneau orange dessine par le code
    if (d->kind == KIND_PORTAL_UFO && !assets->objs[d->tex].id)
    {
        DrawEllipseLines(dst.x + w / 2, dst.y + h / 2, w * 0.4f, h * 0.48f,
            ORANGE);
        DrawEllipseLines(dst.x + w / 2, dst.y + h / 2, w * 0.32f, h * 0.44f,
            ORANGE);
        DrawCircle(dst.x + w / 2, dst.y + h / 2, w * 0.15f, ORANGE);
        return ;
    }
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
    obj->used = 0;
    return obj;
}
