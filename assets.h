#ifndef ASSETS_H
#define ASSETS_H

#include "raylib.h"

typedef enum e_btn
{
    BTN_PLAY, BTN_EDITOR, BTN_QUIT, BTN_BACK, BTN_OPEN, BTN_KEYS,
    BTN_BLOCK, BTN_SPIKE, BTN_SAVE, BTN_LEVEL,
    BTN_OFFICIAL, BTN_CUSTOM, BTN_COUNT
} t_btn;

typedef enum e_tex
{
    TEX_BLOCK1, TEX_BLOCK2, TEX_BLOCK3, TEX_BLOCK4, TEX_BLOCK5, TEX_BLOCK6, TEX_BLOCK7, TEX_BLOCK8, TEX_SPIKE, TEX_SLAB,
    TEX_PAD_YELLOW, TEX_PAD_BLUE, TEX_ORB_YELLOW, TEX_ORB_BLUE,
    TEX_PORTAL_INVERT, TEX_PORTAL_NORMAL,
    TEX_PORTAL_CUBE, TEX_PORTAL_SHIP, TEX_PORTAL_BALL, TEX_PORTAL_WAVE,
    TEX_PORTAL_UFO,
    TEX_STARTPOS, TEX_SPEED_1, TEX_SPEED_2, TEX_SPEED_3,
    TEX_SLOPE_1, TEX_SLOPE_2, TEX_SLOPE_LONG_1, TEX_SLOPE_LONG_2,
    TEX_ORB_GREEN, TEX_ORB_BLACK,
    TEX_ORB_RED, TEX_ORB_PURPLE, TEX_PAD_RED, TEX_PAD_PURPLE, TEX_PORTAL_ROBOT,
    TEX_PORTAL_MINI, TEX_PORTAL_FULL, TEX_SPEED_HALF,
    TEX_SAW, TEX_SAW_PINK, TEX_SAW_GOLD, TEX_FLAT, TEX_WHITE, TEX_MOVE, TEX_ALPHA, TEX_ROTATE, TEX_TOGGLE, TEX_LOCK,
    TEX_COUNT
} t_tex;

typedef struct s_assets
{
    Texture2D player;
    // images facultatives : sans fichier, le jeu dessine des formes
    Texture2D ship;
    Texture2D ball;
    Texture2D wave;
    Texture2D ufo;
    Texture2D bg;
    Texture2D ground;
    Texture2D block;
    Texture2D spike;
    Texture2D buttons[BTN_COUNT];
    Texture2D objs[TEX_COUNT];
} t_assets;

void    load_assets(t_assets *assets);
void    unload_assets(t_assets *assets);
void    draw_texture_rect(Texture2D tex, Rectangle dst, float angle, Color fallback);

#endif