#include "collision.h"
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
int main(void){
    double b=screen_pos_y(100);
    for(int m=0;m<=MODE_UFO;m++){
        t_lvl *l=create_lvl("mini");
        t_player *p=create_player(0,0,b);
        p->mode=m;
        add_obj(create_obj(0,0,b,OBJ_MINI,0),l);
        check_collisions(p,l);
        assert(p->mini && fabs(p->size-.6*b)<.01 && p->mode==(t_mode)m);
        add_obj(create_obj(0,0,b,OBJ_FULL,0),l);
        check_collisions(p,l);
        assert(!p->mini && p->size==b && !p->dead);
        free_lvl(l);free(p);
    }
    t_lvl *l=create_lvl("pads");
    t_player *p=create_player(0,0,b);
    for(int i=0;i<2;i++)add_obj(create_obj(0,0,b,OBJ_PAD_BLUE,0),l);
    check_collisions(p,l);
    assert(p->grav==-1);
    add_obj(create_obj(0,0,b,OBJ_PAD_BLUE,OBJ_FLIP_Y),l);
    check_collisions(p,l);
    assert(p->grav==1);
    free_lvl(l);
    l=create_lvl("decor");
    add_obj(create_obj(b/2,b,b,OBJ_BLOCK7,0),l);
    p->vy=2;
    check_collisions(p,l);
    assert(!p->dead && !p->on_ground && p->vy==2);
    p->noclip=1;
    add_obj(create_obj(0,0,b,OBJ_SPIKE,0),l);
    check_collisions(p,l);
    assert(p->contact && !p->dead);
    free_lvl(l);free(p);
    puts("Mini, pads, decoration, noclip OK");
}
