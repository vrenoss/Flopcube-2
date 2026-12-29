#ifndef PARTICLES_H
#define PARTICLES_H

#include "raylib.h"

void    particles_reset(void);
// n carres partent de pos dans toutes les directions
void    particles_burst(Vector2 pos, Color color, int n, float speed, float life);
// un seul carre avec une vitesse choisie
void    particles_add(Vector2 pos, Vector2 vel, Color color, float life);
void    particles_update(float dt);
void    particles_draw(void);

#endif
