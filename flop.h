#ifndef FLOP_H
#define FLOP_H

#include "assets.h"

# define FLOP_RED CLITERAL(Color){0xFF, 0x1E, 0x00, 0xFF}

// bouton jaune a gros contour noir ; spin = 360 au survol
// renvoie 1 au clic gauche, -1 au clic droit
int     flop_button(Rectangle r, const char *label, Color fill, int spin);
// angle du 360 en cours pour le bouton r
float   flop_spin(Rectangle r);
// cubes, piques et orbs qui tournent et clignotent sur les cotes
void    draw_deco(const t_assets *assets);

#endif
