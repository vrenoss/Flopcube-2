#ifndef EDITOR_UI_H
#define EDITOR_UI_H

#include "app.h"
#define TOOLBAR_Y 532

int     gd_button(Rectangle r, const char *label, int size, int active);
void    palette(t_app *app);
void    celebrate(const char *text);
void    draw_celebration(t_app *app);
void    clip_copy(t_lvl *lvl);
void    clip_paste(t_app *app, Vector2 at);
void    select_all(t_lvl *lvl);
void    draw_help(void);
void    level_menu(t_app *app);

void object_panel(t_app *a);
int next_link(t_lvl *l);
void select_links(t_lvl *l);
void link_selection(t_lvl *l);
#endif
