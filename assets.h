#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"

typedef enum e_btn
{
    BTN_PLAY, BTN_EDITOR, BTN_QUIT, BTN_BACK, BTN_OPEN,
    BTN_BLOCK, BTN_SPIKE, BTN_SAVE, BTN_LEVEL,
    BTN_OFFICIAL, BTN_CUSTOM, BTN_COUNT
} t_btn;

typedef struct s_assets
{
    Texture2D player;
    Texture2D block;
    Texture2D spike;
    Texture2D buttons[BTN_COUNT];
} t_assets;

void    load_assets(t_assets *assets);
void    unload_assets(t_assets *assets);
void    draw_texture_rect(Texture2D tex, Rectangle dst, float angle, Color fallback);

#endif