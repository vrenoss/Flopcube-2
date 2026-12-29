#ifndef EDIT_TOOLS_H
#define EDIT_TOOLS_H

#include "lvl.h"

void    edit_select_all(t_lvl *lvl);
void    edit_copy(const t_lvl *lvl);
// pose le presse-papiers, coin bas gauche sur la case (x, y)
void    edit_paste(t_lvl *lvl, double x, double y);
// copie la selection juste a sa droite
void    edit_duplicate(t_lvl *lvl);
void    edit_mirror(t_lvl *lvl, int vertical);
int     edit_clipboard_size(void);

#endif
