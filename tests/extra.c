#include "collision.h"
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
static double jump_height(int ticks,int mini,t_mode mode)
{
    double b=screen_pos_y(100);
    t_player *p=create_player(0,0,b);
    p->mini=mini;
    if(mini)p->size=b*.6;
    set_mode(p,mode,0);
    p->y=GROUND_Y-p->size;
    double initial=p->y;
    p->on_ground=p->held=p->buffer=1;
    player_jump(p);
    for(int i=0;i<500 && p->vy<0;i++){
        p->held=i<ticks;
        update_physics(p);
    }
    double height=(initial-p->y)/b;
    free(p);
    return height;
}

static double impulse(t_type t)
{
    double b=screen_pos_y(100);
    t_lvl *l=create_lvl("impulse");
    t_player *p=create_player(0,0,b);
    add_obj(create_obj(0,0,b,t,0),l);
    check_collisions(p,l);
    if(t==OBJ_ORB_RED || t==OBJ_ORB_PURPLE) assert(!l->objs[0]->used);
    p->buffer=1;
    check_collisions(p,l);
    assert(l->objs[0]->used && p->vy<0);
    double v=-p->vy;
    free(p);free_lvl(l);
    return v;
}

static void ship_exit(int grav)
{
    double b=screen_pos_y(100);
    t_lvl *l=create_lvl("down");
    t_obj *o=create_obj(0,0,b,OBJ_SLOPE_LONG,OBJ_FLIP_X | (grav<0?OBJ_FLIP_Y:0));
    add_obj(o,l);
    double y=.5*b-grav*b*.5*hypot(1,.5)-.5*b;
    t_player *p=create_player(.5*b,y,b);
    p->mode=MODE_SHIP;p->grav=grav;
    p->vy=grav*screen_pos_x(p->speed)/120;
    move_forward(p,screen_pos_x(p->speed)/PHYSICS_HZ);
    update_physics(p);
    check_collisions(p,l);
    assert(!p->dead && p->slope*grav>0 && p->vy==0);
    p->held=1;
    move_forward(p,screen_pos_x(p->speed)/PHYSICS_HZ);
    update_physics(p);
    check_collisions(p,l);
    assert(!p->dead && !p->slope && p->vy*grav<0);
    free(p);free_lvl(l);
}

int main(void){
    ship_exit(1);ship_exit(-1);
    for(int mini=0;mini<=1;mini++){
        double tap=jump_height(0,mini,MODE_CUBE), hold=jump_height(100,mini,MODE_CUBE);
        double robot=jump_height(200,mini,MODE_ROBOT);
        printf("Mini %d: cube %.5f, hold %.5f, robot %.5f blocks\n",mini,tap,hold,robot);
        assert(fabs(tap-(mini?1.3583:2.1333))<.0001);
        assert(fabs(hold-(mini?1.435:2.233))<.0001);
        assert(fabs(robot-(mini?2.7666:3.5111))<.0001);
        assert(jump_height(1,mini,MODE_ROBOT)<jump_height(70,mini,MODE_ROBOT));
        assert(jump_height(70,mini,MODE_ROBOT)<jump_height(200,mini,MODE_ROBOT));
        assert(jump_height(200,mini,MODE_ROBOT)==jump_height(500,mini,MODE_ROBOT));
    }
    assert(impulse(OBJ_PAD_RED)>impulse(OBJ_PAD_YELLOW));
    assert(impulse(OBJ_PAD_PURPLE)<impulse(OBJ_PAD_YELLOW));
    assert(impulse(OBJ_ORB_RED)>impulse(OBJ_ORB_YELLOW));
    assert(impulse(OBJ_ORB_PURPLE)<impulse(OBJ_ORB_YELLOW));
    puts("Ship release, variable robot jump and new impulses OK");
    double b=screen_pos_y(100);
    for(int m=0;m<=MODE_ROBOT;m++){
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
