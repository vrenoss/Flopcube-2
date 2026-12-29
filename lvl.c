#include "lvl.h"
#include "raylib.h"
#include "screen.h"
#include <stdlib.h>

void add_obj(t_obj *obj, t_lvl *lvl)
{
    lvl->objs[lvl->nb_obj] = obj;
    lvl->nb_obj++;
}

t_lvl *create_lvl(char *name)
{
    t_lvl *lvl = malloc(sizeof(t_lvl));

    if (!lvl)
        return (NULL);

    lvl->nb_obj = 0;
    lvl->objs = malloc(1024 * sizeof *lvl->objs);
    lvl->name = name;
    return lvl;
}

void draw_objs(t_lvl *lvl, t_assets *assets, double camera)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        Rectangle dst = {o->x - camera, o->y, o->w, o->h};

        if (o->type == OBJ_SPIKE)
            DrawTriangle((Vector2){dst.x + dst.width / 2, dst.y},
                (Vector2){dst.x, dst.y + dst.height},
                (Vector2){dst.x + dst.width, dst.y + dst.height}, BLACK);
        else
            draw_texture_rect(assets->block, dst, 0.0f, GREEN);
    }
}

t_lvl *create_test_lvl(void)
{
    double b = screen_pos_x(100);
    int blocks[][3] = {
        {28, 3, 1},
        {40, 3, 1}, {45, 3, 2}, {50, 3, 3},
        {70, 6, 1},
    };
    int spikes[] = {12, 20, 21, 61, 84, 92, 93};
    t_lvl *lvl = create_lvl("test");

    if (!lvl)
        return (NULL);
    for (size_t i = 0; i < sizeof(blocks) / sizeof(blocks[0]); i++)
        for (int col = 0; col < blocks[i][1]; col++)
            for (int row = 0; row < blocks[i][2]; row++)
                add_obj(create_obj((blocks[i][0] + col) * b,
                        GROUND_Y - (row + 1) * b, b, b), lvl);
    for (size_t i = 0; i < sizeof(spikes) / sizeof(spikes[0]); i++)
        add_obj(create_spike(spikes[i] * b, GROUND_Y - b, b), lvl);
    return (lvl);
}