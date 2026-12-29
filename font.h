#ifndef FONT_H
#define FONT_H

#include "raylib.h"

# define FONT_FILE "assets/ComicSansMS.ttf"

void    load_font(void);
void    unload_font(void);
void    text_draw(const char *text, int x, int y, int size, Color color);
int     text_width(const char *text, int size);
// texte centre sur center et tourne de angle degres
void    text_spin(const char *text, Vector2 center, int size, float angle,
            Color color);
void    draw_dancing_two(float x, float y);
void    draw_splash(float x, float y);
void    draw_new_best(int percent, float age, float y);

#endif