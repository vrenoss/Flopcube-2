#ifndef COMMUNITY_H
#define COMMUNITY_H
#include "app.h"
void community_open(t_app *a);
void community_screen(t_app *a);
void community_bests(void);
void community_close(void);
void community_record(int down);
void community_restart(void);
int custom_verified(const t_app *a);
void custom_publish(t_app *a);
void submit_score(t_app *a,int value);
void community_finish(t_app *a);
void level_card(t_app *a);
void open_card(t_app *a,t_screen back,int online);
void score_poll(t_app *a);
#endif
