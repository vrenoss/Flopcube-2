#include "editor_ui.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>

static int focus=-1, fresh;
static char typed[16];

static int number(int x,int y,const char *label,int value,int low,int high,int mixed,int *result){
    int id=y*1280+x;
    int changed=0, step=IsKeyDown(KEY_LEFT_SHIFT)?10:1;
    text_draw(label,x,y+9,21,WHITE);
    if(gd_button((Rectangle){x+202,y,43,43},"-",25,0)){
        value-=step;focus=-1;changed=1;
    }
    if(gd_button((Rectangle){x+390,y,43,43},"+",25,0)){
        value+=step;focus=-1;changed=1;
    }
    Rectangle box={x+249,y,137,43};
    if(CheckCollisionPointRec(GetMousePosition(),box)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        focus=id;fresh=1;
        snprintf(typed,sizeof typed,"%d",value);
    }
    if(focus==id){
        for(int ch=GetCharPressed();ch;ch=GetCharPressed()){
            if((ch>='0'&&ch<='9')||(low<0&&ch=='-')){
                if(fresh || ch=='-')typed[0]=0;
                fresh=0;
                size_t n=strlen(typed);
                if(n<6){typed[n]=ch;typed[n+1]=0;changed=1;}
            }
        }
        if(IsKeyPressed(KEY_BACKSPACE)&&typed[0]){
            typed[strlen(typed)-1]=0;fresh=0;changed=1;
        }
        value=atoi(typed);
        if(IsKeyPressed(KEY_ENTER))focus=-1;
    }
    DrawRectangleRec(box,focus==id?YELLOW_UI:GRAY);
    text_draw(focus==id?typed:mixed?"Mixed":TextFormat("%d",value),x+263,y+8,22,BLACK);
    *result=value<low?low:value>high?high:value;
    return changed;
}

static void field_value(t_lvl *l,int x,int y,const char *name,size_t offset,int low,int high,int trigger){
    int value=0,found=0,mixed=0,next;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(!o->selected || (trigger && !IS_EVENT(o->type)))continue;
        int n=*(int*)((char*)o+offset);
        if(found && value!=n)mixed=1;
        value=n;found=1;
    }
    if(!found || !number(x,y,name,value,low,high,mixed,&next))return;
    invalidate(l);
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(o->selected && (!trigger || IS_EVENT(o->type)))
            *(int*)((char*)o+offset)=next;
    }
}
#define PROP(y,label,key,lo,hi) field_value(l,144,y,label,offsetof(t_obj,key),lo,hi,0)
#define PARAM(y,label,key,lo,hi) field_value(l,690,y,label,offsetof(t_obj,key),lo,hi,1)

static void membership_panel(t_lvl *l){
    static int id=1,page;
    static int counts[65536],ids[65536];
    int total=0,selected=0,next;
    if(number(144,320,"Group ID",id,1,65535,0,&next))id=next;
    int action=0;
    if(gd_button((Rectangle){144,374,207,43},"Add group",20,0))action=1;
    if(gd_button((Rectangle){361,374,216,43},"Remove group",20,0))action=-1;
    if(action){invalidate(l);focus=-1;}
    memset(counts,0,sizeof counts);
    int failed=0;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(!o->selected)continue;
        selected++;
        if(action && group_edit(o,id,action>0)<0)failed=1;
        for(int j=0;j<group_count(o);j++)counts[group_at(o,j)]++;
    }
    for(int k=1;k<=65535;k++)if(counts[k])ids[total++]=k;
    if(action>0)for(int k=0;k<total;k++)if(ids[k]==id)page=k/8;
    if(page*8>=total)page=total?(total-1)/8:0;
    text_draw(failed?"Out of memory":TextFormat("Groups (%d)    * partial selection",total),144,432,18,WHITE);
    for(int k=0;k<8 && page*8+k<total;k++){
        int gid=ids[page*8+k];
        if(gd_button((Rectangle){144+k%4*110,462+k/4*44,104,41},
            TextFormat("%d%s",gid,counts[gid]==selected?"":" *"),18,gid==id)){
            id=gid;focus=-1;
        }
    }
    if(page && gd_button((Rectangle){144,562,65,41},"<",22,0))page--;
    if(total>8)text_draw(TextFormat("%d / %d",page+1,(total+7)/8),218,572,17,WHITE);
    if((page+1)*8<total && gd_button((Rectangle){349,562,65,41},">",22,0))page++;
}

void object_panel(t_app *a){
    static const char *curves[]={"Linear","Quad in","Quad out","Quad in/out","Cubic in","Cubic out",
        "Cubic in/out","Sine in/out","Back in","Back out","Elastic out","Bounce out","Expo in/out"};
    t_lvl *l=a->lvl;
    DrawRectangle(0,0,1280,720,Fade(BLACK,.74f));
    DrawRectangle(94,57,1092,606,DARK_BG);
    if(a->level_menu==4){
        int next;
        text_draw("Editor layer",144,86,35,YELLOW_UI);
        text_draw("Click the number and type a layer ID.",144,144,21,WHITE);
        if(number(144,230,"Layer",l->filter?l->filter-1:0,0,65535,0,&next)){
            l->filter=next+1;
            for(size_t i=0;i<l->nb_obj;i++)l->objs[i]->selected=0;
            l->selected_count=0;
        }
        if(gd_button((Rectangle){478,579,324,54},"Done",26,0)||IsKeyPressed(KEY_ESCAPE)){
            focus=-1;a->level_menu=0;
        }
        return;
    }
    text_draw("Object settings",144,86,35,YELLOW_UI);
    text_draw("Click a number to type. Shift +/- changes by 10.",144,144,19,LIGHTGRAY);
    PROP(200,"Z order",z,-32768,32767);
    PROP(260,"Editor layer",layer,0,65535);
    membership_panel(l);
    t_obj *t=NULL;
    int mixed=0;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(!o->selected || !IS_EVENT(o->type))continue;
        if(t && o->type!=t->type)mixed=1;
        t=o;
    }
    if(t){
        text_draw(mixed?"Triggers":obj_def(t->type)->name,690,86,35,YELLOW_UI);
        PARAM(200,"Target group",target,0,65535);
        if(!mixed){
            if(t->type!=OBJ_TOGGLE){
                PARAM(260,"Duration (ms)",duration,0,65535);
                if(gd_button((Rectangle){690,320,433,44},TextFormat("Easing   /   %s",curves[t->ease]),22,0)){
                    int next=(t->ease+1)%EASE_COUNT;
                    invalidate(l);
                    for(size_t i=0;i<l->nb_obj;i++)
                        if(l->objs[i]->selected && l->objs[i]->type==t->type)l->objs[i]->ease=next;
                }
            }
            if(t->type==OBJ_MOVE){
                PARAM(380,"X (tenths)",dx,-32768,32767);
                PARAM(440,"Y (tenths)",dy,-32768,32767);
                text_draw("10 = one block. Positive Y moves up.",690,510,19,WHITE);
            }
            if(t->type==OBJ_ALPHA)PARAM(380,"Opacity (%)",opacity,0,100);
            if(t->type==OBJ_ROTATE){
                PARAM(380,"Degrees (CW)",degrees,-32768,32767);
                PARAM(440,"Pivot group",pivot,0,65535);
            }
            if(t->type==OBJ_TOGGLE || t->type==OBJ_ROTATE){
                const char *label=t->type==OBJ_TOGGLE?(t->flags?"ON  /  Enable":"OFF  /  Disable"):
                    (t->flags?"Orientation locked":"Rotate sprites");
                if(gd_button((Rectangle){690,t->type==OBJ_TOGGLE?270:500,433,44},label,22,t->flags)){
                    int value=!t->flags;
                    invalidate(l);
                    for(size_t i=0;i<l->nb_obj;i++)
                        if(l->objs[i]->selected && l->objs[i]->type==t->type)l->objs[i]->flags=value;
                }
            }
        }else text_draw("Select one trigger type for more settings.",690,276,19,WHITE);
    }else{
        int legacy=0;
        for(size_t i=0;i<l->nb_obj;i++){
            t_obj *o=l->objs[i];
            if(o->selected && o->type>=OBJ_OLD_SAW && o->type<=OBJ_OLD_FLAT)legacy++;
        }
        if(legacy && gd_button((Rectangle){690,390,430,54},"Upgrade selected v7 hazards",20,0)){
            invalidate(l);
            for(size_t i=0;i<l->nb_obj;i++){
                t_obj *o=l->objs[i];
                if(o->selected && o->type>=OBJ_OLD_SAW && o->type<=OBJ_OLD_FLAT)
                    o->type=OBJ_SAW+(o->type-OBJ_OLD_SAW);
            }
        }
        text_draw("Triggers",690,200,30,YELLOW_UI);
        text_draw("Build > Triggers, then select a trigger",690,255,21,WHITE);
        text_draw("to set its target and timing here.",690,289,21,WHITE);
    }
    if(gd_button((Rectangle){478,579,324,54},"Done",26,0)||IsKeyPressed(KEY_ESCAPE)){
        focus=-1;a->level_menu=0;
        for(size_t i=0;i<l->nb_obj;i++)if(!editable(l,l->objs[i]))l->objs[i]->selected=0;
        l->selected_count=-1;
    }
}

int next_link(t_lvl *l){
    static unsigned char used[65536];
    memset(used,0,sizeof used);
    for(size_t i=0;i<l->nb_obj;i++)used[l->objs[i]->link]=1;
    for(int k=1;k<=65535;k++)if(!used[k])return k;
    return 0;
}
void link_selection(t_lvl *l){
    int id=-1;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(o->selected)id=id<0?o->link:id==o->link?id:0;
    }
    if(id<0)return;
    int new_id=id?0:next_link(l);
    if(!id&&!new_id)return;
    invalidate(l);
    for(size_t i=0;i<l->nb_obj;i++)if(l->objs[i]->selected)l->objs[i]->link=new_id;
    celebrate(new_id?"LINKED":"UNLINKED");
}
void select_links(t_lvl *l){
    static unsigned char marked[65536];
    memset(marked,0,sizeof marked);
    for(size_t i=0;i<l->nb_obj;i++)if(l->objs[i]->selected)marked[l->objs[i]->link]=1;
    marked[0]=0;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(marked[o->link]&&editable(l,o))o->selected=1;
    }
    l->selected_count=-1;
}
