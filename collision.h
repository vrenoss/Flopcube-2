#ifndef COLLISION_H
#define COLLISION_H

#include "player.h"
#include "lvl.h"

# define BLUE_RATIO 0.3

void    check_collisions(t_player *player, t_lvl *lvl);
void    draw_hitboxes(t_player *player, t_lvl *lvl, double alpha);

#endif
