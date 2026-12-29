#ifndef STARTPOS_H
#define STARTPOS_H

#include "lvl.h"
#include "player.h"

// le startpos le plus loin dans le niveau, NULL s'il n'y en a pas
t_obj   *find_startpos(const t_lvl *lvl);
// place le joueur dessus et renvoie l'instant de la musique, en secondes
double  apply_startpos(t_player *p, const t_lvl *lvl, const t_obj *start);

#endif
