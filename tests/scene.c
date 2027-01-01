#include "collision.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

static t_obj *put(t_lvl *l,t_type type,int x,int group){
    double b=screen_pos_x(100);
    t_obj *o=create_obj(x*b,GROUND_Y-b,b,type,0);
    o->group=group;add_obj(o,l);
    return o;
}

static void benchmark(int count){
    t_lvl *l=create_lvl("bench");
    for(int i=0;i<count;i++){
        t_obj *o=put(l,OBJ_BLOCK1,i%6000,0);
        o->y-=screen_pos_x(100)*(2+i/6000);
    }
    t_player *p=create_player(PLAYER_SCREEN_X,GROUND_Y-screen_pos_x(100),screen_pos_x(100));
    scene_reset(l);
    clock_t start=clock();
    for(int i=0;i<72000;i++){
        p->prev_x=p->x;
        p->x+=screen_pos_x(SPEED_1)/PHYSICS_HZ;
        check_collisions(p,l);
    }
    printf("%d objects: 72000 collision steps %.2f ms\n",count,(clock()-start)*1000./CLOCKS_PER_SEC);
    assert(!p->dead);
    free_lvl(l);free(p);
}

int main(void){
    double b=screen_pos_x(100);
    t_lvl *l=create_lvl("scene");
    t_obj *a=put(l,OBJ_SAW,10,1),*pivot=put(l,OBJ_WHITE,10,2);
    assert(group_edit(a,65535,1)==1 && group_edit(a,1,1)==0);
    assert(group_edit(a,12,1)==1 && group_edit(a,12,0)==1);
    assert(group_count(a)==2 && group_at(a,1)==65535);
    a->z=4;a->layer=65535;a->link=19;a->color=PINK;pivot->z=-5;
    t_obj *m=put(l,OBJ_MOVE,1,0);m->dx=20;m->dy=10;
    t_obj *fade=put(l,OBJ_ALPHA,1,0);
    fade->opacity=20;
    t_obj *rot=put(l,OBJ_ROTATE,2,0);rot->pivot=2;rot->duration=0;
    put(l,OBJ_TOGGLE,3,0);
    put(l,OBJ_TOGGLE,4,0)->flags=1;
    t_obj *d=put(l,OBJ_WHITE,20,0);
    d->w=d->h=screen_pos_x(137);d->y=GROUND_Y-d->w;
    put(l,OBJ_MOVE,5,0)->target=65535;
    t_obj *other=put(l,OBJ_ALPHA,5,0);
    other->target=65535;other->opacity=50;other->duration=0;
    put(l,OBJ_TOGGLE,5,0)->target=65535;
    put(l,OBJ_TOGGLE,6,0)->flags=1;
    assert(save_lvl(l,"tests/s7.lvl"));
    t_lvl *copy=load_lvl("tests/s7.lvl");
    assert(copy && copy->objs[0]->layer==65535 && copy->objs[0]->link==19);
    assert(group_at(copy->objs[0],1)==65535 && group_count(copy->objs[0])==2);
    assert(copy->objs[1]->z==-5 && copy->objs[2]->dy==10);
    assert(fabs(copy->objs[7]->w-d->w)<.001);
    assert(ColorToInt(copy->objs[0]->color)==ColorToInt(PINK));
    free_lvl(copy);remove("tests/s7.lvl");
    scene_reset(l);
    t_lvl v=nearby(l,9.5*b,11*b,1);
    assert(v.nb_obj==2 && v.objs[0]==pivot && v.objs[1]==a);
    for(int i=0;i<=720;i++)scene_step(l,b);
    assert(fabs(a->x/b-12)<.001 && fabs(a->alpha-.2)<.001);
    scene_step(l,2*b);
    assert(fabs(a->x/b-11)<.001 && fabs(a->y-(GROUND_Y+b))<.001 && a->angle==90);
    scene_step(l,3*b);
    assert(a->disabled && !nearby(l,9*b,12*b,0).nb_obj);
    scene_step(l,4*b);
    assert(!a->disabled && nearby(l,9*b,12*b,0).nb_obj==1);
    for(int i=0;i<=720;i++)scene_step(l,6*b);
    assert(a->disabled && fabs(a->alpha-.1)<.001 && fabs(a->x/b-12)<.001);
    scene_restore(l,361);
    assert(fabs(a->x/b-11)<.001 && fabs(a->alpha-.6)<.001 && !a->angle);
    for(int k=0;k<EASE_COUNT;k++){
        scene_reset(l);m->ease=k;
        for(int i=0;i<=720;i++)scene_step(l,b);
        assert(fabs(a->x/b-12)<.001);
    }
    scene_free(l);
    assert(a->x==10*b && !a->angle && a->alpha==1);
    free_lvl(l);
    puts("Trigger timeline, pivot, easing, v7, depth and checkpoint OK");
    double radii[]={12,21.6,32.3};
    for(int i=0;i<3;i++){
        Rectangle box=obj_hit_rect(OBJ_SAW+i,0,0,30,0);
        assert(fabs(box.width/2-radii[i])<.001);
    }
    Rectangle low=obj_hit_rect(OBJ_FLAT,0,0,30,0);
    assert(fabs(low.width-9)<.001 && fabs(low.height-6)<.001);
    puts("v8 multiple groups, stacked alpha, toggle, saw radii and flat spike OK");
    benchmark(6000);benchmark(96000);
}
