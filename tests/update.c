#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../editor.c"
#include "../game.c"
#include "../keys.c"

double GetTime(void){return 1.0;}

int main(void){
    double b=screen_pos_y(100);
    t_lvl *l=create_lvl("group");
    add_obj(create_obj(b,0,b,OBJ_BLOCK1,0),l);
    add_obj(create_obj(2*b,0,b,OBJ_SLOPE_LONG,OBJ_FLIP_X),l);
    add_obj(create_obj(7*b,0,b,OBJ_BLOCK2,0),l);
    l->objs[0]->selected=l->objs[1]->selected=1;
    rotate_selection(l,1);
    assert(fabs(l->objs[0]->x-2*b)<.01 && fabs(l->objs[0]->y+b)<.01);
    assert(fabs(l->objs[1]->y)<.01 && l->objs[1]->rot==(OBJ_FLIP_Y|1));
    assert(l->objs[2]->x==7*b && !l->objs[2]->rot);
    rotate_selection(l,3);
    assert(fabs(l->objs[0]->x-b)<.01 && fabs(l->objs[1]->x-2*b)<.01);
    assert(l->objs[1]->rot==OBJ_FLIP_X);
    free_lvl(l);
    static t_app a;
    a.back=COMMUNITY;
    strcpy(a.lvl_path,"community/UpdateTest_999.lvl");
    assert(record(&a,42) && a.new_best==42);
    assert(stats_read(a.lvl_path).best==42);
    assert(!record(&a,39));
    a.assisted=1;
    assert(!record(&a,100) && stats_read(a.lvl_path).best==42);
    default_keys();assert(g_keys[ACT_NOCLIP][0]==KEY_N);
    assign(ACT_NOCLIP,0,KEY_J);
    load_keys();assert(g_keys[ACT_NOCLIP][0]==KEY_J);
    puts("Selection, Community best, assisted run and key persistence OK");
}
