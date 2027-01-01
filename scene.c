#include "lvl.h"
#include "player.h"
#include <stdlib.h>
#include <limits.h>
#include <math.h>
#include <string.h>

// Four cells per bucket. Doubly linked lists allow O(1) relocations.
#define BUCKETS 4096
typedef struct node {
    t_obj *o;
    double x,y;
    struct node *next, **prev;
} Node;
typedef struct member {
    Node *node;
    struct member *next;
} Member;
typedef struct {
    Member *first;
    double alpha;
    int off;
} Group;
typedef struct event {
    t_obj *o;
    int start;
    double last, initial, cx, cy;
} Event;
typedef struct scene {
    Node *bins[BUCKETS], *nodes;
    Member *members;
    Group *groups;
    int max_group;
    t_obj **view, **colors, **physics;
    int first,last,valid,band;
    size_t nearby_count;
    Event *events, **active;
    int tick, count, cursor, running, ncolors, playing;
    double top;
} Scene;

static int bucket(double x){
    return (int)fmin(BUCKETS-1,fmax(0,floor(x/screen_pos_x(400))));
}
static void insert(Scene *s,Node *n){
    s->valid=0;
    Node **head=&s->bins[bucket(n->o->x)];
    if(n->prev){
        *n->prev=n->next;
        if(n->next)n->next->prev=n->prev;
    }
    n->next=*head;
    if(*head)(*head)->prev=&n->next;
    *head=n;n->prev=head;
}
static int order(const void *a,const void *b){
    return (*(t_obj *const*)a)->order-(*(t_obj *const*)b)->order;
}
static int depth(const void *a,const void *b){
    int d=(*(t_obj *const*)a)->z-(*(t_obj *const*)b)->z;
    return d?d:order(a,b);
}
static int position(const void *a,const void *b){
    double d=(*(t_obj *const*)a)->x-(*(t_obj *const*)b)->x;
    return d<0?-1:d>0?1:order(a,b);
}
static int event_order(const void *a,const void *b){
    return position(&((const Event*)a)->o,&((const Event*)b)->o);
}
void scene_free(t_lvl *l){
    Scene *s=l->scene;
    free(l->segments);l->segments=NULL;
    if(!s)return;
    if(s->playing){
        for(size_t i=0;i<l->nb_obj;i++){
            Node *n=s->nodes+i;
            n->o->x=n->x;n->o->y=n->y;
            n->o->angle=0;n->o->alpha=1;n->o->disabled=0;
        }
    }
    free(s->members);free(s->groups);free(s->nodes);free(s->events);free(s->active);
    free(s->physics);free(s->view);free(s->colors);free(s);l->scene=NULL;
}
void invalidate(t_lvl *l){
    scene_free(l);l->dirty=1;l->selected_count=-1;
}
static Scene *build(t_lvl *l){
    if(l->scene)return l->scene;
    Scene *s=l->scene=calloc(1,sizeof *s);
    if(!s)return NULL;
    size_t n=l->nb_obj+1;
    size_t links=0;
    int max=0;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        int count=group_count(o);
        links+=count;
        if(count && group_at(o,count-1)>max)max=group_at(o,count-1);
        if(o->target>max)max=o->target;
        if(o->pivot>max)max=o->pivot;
        s->count+=IS_EVENT(o->type);
    }
    s->nodes=calloc(n,sizeof(Node));
    s->view=malloc(n*sizeof(t_obj*));
    s->physics=malloc(n*sizeof(t_obj*));
    s->colors=malloc(n*sizeof(t_obj*));
    s->groups=calloc(max+1,sizeof(Group));
    s->max_group=max;
    s->members=calloc(links+1,sizeof(Member));
    links=0;
    s->events=calloc(s->count+1,sizeof(Event));
    s->active=malloc((s->count+1)*sizeof(Event*));
    if(!s->members||!s->physics||!s->nodes||!s->view||!s->colors||!s->groups||!s->events||!s->active){
        scene_free(l);return NULL;
    }
    int e=0;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        o->order=i;
        Node *p=s->nodes+i;
        p->o=o;p->x=o->x;p->y=o->y;
        insert(s,p);
        if(obj_def(o->type)->hit.width>0 && o->y<s->top)s->top=o->y;
        if(IS_EVENT(o->type))s->events[e++].o=o;
        else if(o->type==OBJ_COLOR)s->colors[s->ncolors++]=o;
        else if(o->group && o->type!=OBJ_STARTPOS){
            for(int j=0;j<group_count(o);j++){
                Group *g=s->groups+group_at(o,j);
                Member *m=s->members+links++;
                m->node=p;m->next=g->first;g->first=m;
            }
        }
    }
    qsort(s->events,e,sizeof(Event),event_order);
    qsort(s->colors,s->ncolors,sizeof(t_obj*),position);
    return s;
}
Color scene_color(t_lvl *l,double x){
    Scene *s=build(l);
    if(!s)return l->bg;
    int lo=0,hi=s->ncolors;
    while(lo<hi){
        int m=(lo+hi)/2;
        if(s->colors[m]->x<=x)lo=m+1;else hi=m;
    }
    return lo?s->colors[lo-1]->color:l->bg;
}
double ceiling_y(t_lvl *l){return l->scene?l->scene->top:0;}
int editable(const t_lvl *l,const t_obj *o){return !l->filter||o->layer==l->filter-1;}

// A borrowed result, valid until the next query or edit.
static t_lvl query(t_lvl *l,double left,double right,int visual,int band){
    Scene *s=build(l);
    t_lvl v=*l;
    if(!s)return v;
    v.objs=visual?s->view:s->physics;v.nb_obj=0;
    int first=bucket(left-screen_pos_x(600));
    int end=bucket(right+screen_pos_x(600));
    if(!visual && s->valid && s->band==band && first==s->first && end==s->last){
        v.nb_obj=s->nearby_count;
        return v;
    }
    for(int i=first;i<=end;i++){
        for(Node *p=s->bins[i];p;p=p->next){
            t_obj *o=p->o;
            if(o->disabled || (visual && (o->x+3*o->w<left || o->x-2*o->w>right)))continue;
            if(!visual && obj_def(o->type)->hit.width<=0)continue;
            if(!visual && band!=INT_MAX && (o->y<(band-2)*screen_pos_x(400)
                || o->y>(band+3)*screen_pos_x(400)))continue;
            v.objs[v.nb_obj++]=o;
        }
    }
    if(v.nb_obj>1)qsort(v.objs,v.nb_obj,sizeof(t_obj*),visual?depth:order);
    if(!visual){
        s->band=band;s->first=first;s->last=end;s->valid=1;s->nearby_count=v.nb_obj;
    }
    return v;
}
t_lvl nearby(t_lvl *l,double left,double right,int visual){
    return query(l,left,right,visual,INT_MAX);
}
t_lvl collision_view(t_lvl *l,double x,double y,double size){
    return query(l,x-screen_pos_x(400),x+size+screen_pos_x(400),0,(int)floor(y/screen_pos_x(400)));
}
void draw_pass(t_lvl *v,t_assets *assets,int front,double time){
    for(size_t i=0;i<v->nb_obj;i++){
        t_obj *o=v->objs[i];
        if((o->z>0)==front && o->type!=OBJ_COLOR && o->type!=OBJ_STARTPOS && !IS_EVENT(o->type))
            draw_instance(o,assets,1,time);
    }
}
static double ease(int mode,double t){
    if(t>=1 || t<=0)return t;
    double u=1-t;
    switch(mode){
        case 1:return t*t;
        case 2:return 1-u*u;
        case 3:return t<.5?2*t*t:1-2*u*u;
        case 4:return t*t*t;
        case 5:return 1-u*u*u;
        case 6:return t<.5?4*t*t*t:1-4*u*u*u;
        case 7:return .5-.5*cos(PI*t);
        case 8:return t*t*(2.70158*t-1.70158);
        case 9:return 1-u*u*(2.70158*u-1.70158);
        case 10:return 1-pow(2,-10*t)*cos(20*PI*t/3);
        case 11:
            if(t<1/2.75)return 7.5625*t*t;
            if(t<2/2.75){t-=1.5/2.75;return 7.5625*t*t+.75;}
            if(t<2.5/2.75){t-=2.25/2.75;return 7.5625*t*t+.9375;}
            t-=2.625/2.75;return 7.5625*t*t+.984375;
        case 12:return t<.5?pow(2,20*t-10)/2:1-pow(2,10-20*t)/2;
        default:return t;
    }
}
static void center(Event *e,Member *list){
    double x=0,y=0;
    int count=0;
    for(;list;list=list->next){
        Node *p=list->node;
        x+=p->o->x+p->o->w*.5;y+=p->o->y+p->o->w*.5;count++;
    }
    if(count){e->cx=x/count;e->cy=y/count;}
}
static int advance(Scene *s,Event *e){
    t_obj *t=e->o;
    double f=t->duration?fmin(1,(s->tick-e->start)*1000./(PHYSICS_HZ*t->duration)):1;
    if(t->type==OBJ_TOGGLE)f=1;
    double k=ease(t->ease,f),delta=k-e->last;
    e->last=k;
    double a=delta*t->degrees,co=1,si=0;
    if(t->type==OBJ_ROTATE){
        if(t->pivot)center(e,s->groups[t->pivot].first);
        co=cos(a*DEG2RAD);si=sin(a*DEG2RAD);
    }
    Group *g=s->groups+t->target;
    int change=0;
    if(t->type==OBJ_TOGGLE){
        change=(!t->flags)-g->off;
        g->off=!t->flags;
        s->valid=0;
    }
    if(t->type==OBJ_ALPHA)g->alpha=fmin(1,fmax(0,e->initial+(t->opacity*.01-e->initial)*k));
    for(Member *m=g->first;m;m=m->next){
        Node *p=m->node;
        t_obj *o=p->o;
        if(t->type==OBJ_TOGGLE)o->disabled+=change;
        else if(t->type==OBJ_ALPHA){
            o->alpha=1;
            for(int i=0;i<group_count(o);i++)o->alpha*=s->groups[group_at(o,i)].alpha;
        }
        else {
            int old=bucket(o->x);
            double previous_y=o->y;
            if(t->type==OBJ_MOVE){
                o->x+=delta*t->dx*screen_pos_x(10);
                o->y-=delta*t->dy*screen_pos_x(10);
            }else{
                double x=o->x+o->w*.5-e->cx,y=o->y+o->w*.5-e->cy;
                o->x+=x*(co-1)-y*si;o->y+=x*si+y*(co-1);
                if(!t->flags)o->angle+=a;
            }
            if(bucket(o->x)!=old)insert(s,p);
            if(s->valid && previous_y!=o->y && old>=s->first && old<=s->last)s->valid=0;
        }
    }
    return f<1;
}
static void update(Scene *s){
    int keep=0;
    for(int i=0;i<s->running;i++)
        if(advance(s,s->active[i]))s->active[keep++]=s->active[i];
    s->running=keep;
}
static void start_event(Scene *s,Event *e){
    t_obj *t=e->o;
    Member *p=s->groups[t->target].first;
    e->start=s->tick;
    if(!p)return;
    e->last=0;e->initial=s->groups[t->target].alpha;
    if(t->type==OBJ_ROTATE)center(e,p);
    if(t->type==OBJ_ALPHA){
        int keep=0;
        for(int i=0;i<s->running;i++){
            t_obj *old=s->active[i]->o;
            if(old->type!=OBJ_ALPHA || old->target!=t->target)s->active[keep++]=s->active[i];
        }
        s->running=keep;
    }
    if(advance(s,e))s->active[s->running++]=e;
}
void scene_reset(t_lvl *l){
    Scene *s=build(l);
    if(!s)return;
    if(s->playing)for(size_t i=0;i<l->nb_obj;i++){
        Node *p=s->nodes+i;
        t_obj *o=p->o;
        o->x=p->x;o->y=p->y;o->alpha=1;o->angle=0;o->disabled=0;
        insert(s,p);
    }
    for(int i=0;i<=s->max_group;i++){
        s->groups[i].alpha=1;s->groups[i].off=0;
    }
    s->playing=1;s->cursor=s->tick=s->running=0;
}
void scene_step(t_lvl *l,double x){
    Scene *s=l->scene;
    if(!s||!s->playing)return;
    s->tick++;
    update(s);
    while(s->cursor<s->count && s->events[s->cursor].o->x<=x)
        start_event(s,s->events+s->cursor++);
}
int scene_time(t_lvl *l){return l->scene?l->scene->tick:0;}
void scene_restore(t_lvl *l,int tick){
    Scene *s=l->scene;
    if(!s)return;
    int count=s->cursor;
    scene_reset(l);
    while(s->tick<tick){
        if(!s->running && (s->cursor==count || s->events[s->cursor].start>tick)){
            s->tick=tick;break;
        }
        if(!s->running)s->tick=s->events[s->cursor].start-1;
        s->tick++;
        update(s);
        while(s->cursor<count && s->events[s->cursor].start==s->tick)
            start_event(s,s->events+s->cursor++);
    }
}
