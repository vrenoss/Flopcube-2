#ifndef EFFECTS_H
#define EFFECTS_H
#include "player.h"
#include "obj.h"

void fx_reset(void);
void fx_tick(void);
void fx_trigger(t_kind kind, Rectangle box, float size);
void fx_player(const t_player *p, int was_grounded);
void fx_draw(void);
void draw_special_orb(t_kind kind, Rectangle box, float alpha, int rot);
#endif
