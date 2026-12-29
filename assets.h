#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"

typedef struct s_assets
{
    Texture2D player;
    Texture2D block;
} t_assets;

void    load_assets(t_assets *assets);
void    unload_assets(t_assets *assets);
void    draw_texture_rect(Texture2D tex, Rectangle dst, float angle, Color fallback);

#endif