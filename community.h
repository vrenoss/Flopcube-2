#ifndef COMMUNITY_H
#define COMMUNITY_H
#include "app.h"
void community_open(t_app *a);
void community_screen(t_app *a);
void community_close(void);
void community_record(int down);
void community_restart(void);
void community_finish(t_app *a);
#endif
