#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../editor_ui.h"
static Vector2 pointer;
static Vector2 test_pointer(void){return pointer;}
static bool test_held(int k){return k==MOUSE_BUTTON_LEFT;}
static int test_button(Rectangle r,const char *label,int size,int active){
    (void)label;(void)size;(void)active;
    assert(r.y>=TOOLBAR_Y && r.y+r.height<=SCREEN_Y && r.x+r.width<=SCREEN_X);
    return CheckCollisionPointRec(pointer,r);
}
static void test_text(const char *s,int x,int y,int z,Color c){
    (void)s;(void)x;(void)y;(void)z;(void)c;
}
static void test_rect(int x,int y,int w,int h,Color c){
    (void)x;(void)y;(void)w;(void)h;(void)c;
}
#define GetMousePosition test_pointer
#define IsMouseButtonDown test_held
#define gd_button test_button
#define DrawRectangle test_rect
#define text_draw test_text
#include "../editor.c"
#undef GetMousePosition
#undef IsMouseButtonDown
#undef gd_button
#undef DrawRectangle
#undef text_draw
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
    l->objs[0]->type=OBJ_COLOR;
    l->objs[0]->color=RED;
    l->start_mode=MODE_ROBOT;
    l->start_speed=3;
    assert(fabs(speed_value(3)/100-8.372)<1e-8);
    assert(fabs(time_at_x(l,b,PLAYER_SCREEN_X+b*8.372)-1)<1e-7);
    move_selection(l,.025,0);
    assert(fabs(l->objs[0]->x/b-1.025)<.00001);
    for(int i=0;i<10;i++)scale_selection(l,-1);
    assert(l->objs[0]->w==b*.25 && l->objs[2]->w==b);
    assert(save_lvl(l,"tiny.lvl"));
    t_lvl *tmp=load_lvl("tiny.lvl");
    assert(tmp && tmp->start_speed==3 && fabs(tmp->objs[0]->x/b-1.025)<.00001);
    assert(tmp && tmp->start_mode==MODE_ROBOT && tmp->objs[0]->w==b*.25);
    assert(ColorToInt(level_color(tmp,0))==ColorToInt(BG_DEFAULT));
    assert(ColorToInt(level_color(tmp,2*b))==ColorToInt(RED));
    free_lvl(tmp);
    for(int i=0;i<10;i++)scale_selection(l,1);
    assert(l->objs[0]->w==b*2 && fabs(l->objs[0]->y+b)<.01);
    free_lvl(l);
    static t_app a;
    a.lvl=create_lvl("tools");
    add_obj(create_obj(b,GROUND_Y-b,b,OBJ_COLOR,0),a.lvl);
    a.edit_zoom=1;
    pointer=(Vector2){200,550};
    toolbar(&a);assert(a.editing && !mouse_on_grid());
    pointer=(Vector2){75,670};
    toolbar(&a);assert(count_selected(a.lvl)==1);
    pointer=(Vector2){390,616};
    for(int i=0;i<3;i++)toolbar(&a);
    assert(move_step(&a)==.025);
    pointer=(Vector2){665,613};toolbar(&a);
    assert(fabs(a.lvl->objs[0]->x/b-1.025)<.00001);
    pointer=(Vector2){235,614};toolbar(&a);assert(a.free_move);
    pointer=(Vector2){100,500};begin_drag(&a);assert(a.dragging);
    pointer=(Vector2){120,510};drag_selection(&a);
    assert(fabs(a.lvl->objs[0]->x/b-1.325)<.00001);
    assert(fabs(a.lvl->objs[0]->y-(GROUND_Y-b))<.00001);
    pointer=(Vector2){800,670};toolbar(&a);assert(a.level_menu==2);
    a.level_menu=0;
    add_obj(create_obj(2*b,GROUND_Y-b,b,OBJ_WHITE,0),a.lvl);
    a.lvl->objs[1]->layer=4;
    select_all(a.lvl);link_selection(a.lvl);
    assert(a.lvl->objs[0]->link==a.lvl->objs[1]->link && a.lvl->objs[0]->link);
    clear_selection(a.lvl);a.lvl->objs[0]->selected=1;select_links(a.lvl);
    assert(count_selected(a.lvl)==2);
    group_edit(a.lvl->objs[0],2,1);group_edit(a.lvl->objs[0],9,1);
    history_reset(&a);
    clip_copy(a.lvl);clip_paste(&a,(Vector2){5*b,GROUND_Y});
    group_edit(a.lvl->objs[0],2,0);
    assert(group_at(a.lvl->objs[2],1)==9 && group_count(a.lvl->objs[0])==1);
    assert(a.lvl->objs[2]->link!=a.lvl->objs[0]->link);
    assert(a.lvl->objs[2]->link==a.lvl->objs[3]->link);
    a.lvl->filter=5;select_all(a.lvl);
    assert(count_selected(a.lvl)==2 && !a.lvl->objs[0]->selected);
    free_lvl(a.lvl);
    puts("Toolbar clicks, free move and 1/40 steps OK");
    a.back=COMMUNITY;
    strcpy(a.lvl_path,"community/UpdateTest_999.lvl");
    assert(record(&a,42) && a.new_best==42);
    assert(stats_read(a.lvl_path).best==42);
    assert(!record(&a,39));
    a.assisted=1;
    assert(!record(&a,100) && stats_read(a.lvl_path).best==42);
    limit=144;volume=37;counter=0;sync_on=0;save_preferences();
    limit=720;volume=100;counter=sync_on=1;read_preferences();
    assert(limit==144 && volume==37 && !show_fps() && !sync_on && !save_error);
    puts("Display and volume preferences OK");
    default_keys();assert(g_keys[ACT_RESPAWN][0]==KEY_R);assert(g_keys[ACT_NOCLIP][0]==KEY_N);
    assign(ACT_NOCLIP,0,KEY_J);
    load_keys();assert(g_keys[ACT_NOCLIP][0]==KEY_J);
    puts("Selection, Community best, assisted run and key persistence OK");
}
