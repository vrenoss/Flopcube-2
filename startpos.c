#include "startpos.h"
#include <stdlib.h>

double speed_value(int index)
{
    return (index == 3 ? SPEED_HALF : index == 2 ? SPEED_3 : index == 1 ? SPEED_2 : SPEED_1);
}

typedef struct s_event
{
    double          x;      // x du joueur quand il touche le portail
    double          center; // milieu du portail, pour le sol et le plafond
    t_kind          kind;
} t_event;

t_obj *find_startpos(const t_lvl *lvl)
{
    t_obj *found = NULL;

    for (size_t i = 0; i < lvl->nb_obj; i++)
        if (lvl->objs[i]->type == OBJ_STARTPOS
            && (!found || lvl->objs[i]->x > found->x))
            found = lvl->objs[i];
    return (found);
}

static int by_x(const void *a, const void *b)
{
    double d = ((const t_event *)a)->x - ((const t_event *)b)->x;

    return ((d > 0) - (d < 0));
}

// On rejoue les portails dans l'ordre, en supposant qu'ils sont tous pris :
// le temps est la somme de chaque distance divisee par sa vitesse.
double apply_startpos(t_player *p, const t_lvl *lvl, const t_obj *start)
{
    t_event *events = malloc((lvl->nb_obj + 1) * sizeof *events);
    size_t count = 0;
    double x = p->x;
    double time = 0;

    if (!events)
        return (0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];
        const t_def *d = obj_def(o->type);
        Rectangle box = obj_hit_rect(o->type, o->x, o->y, o->w, o->rot);

        if (d->kind==KIND_PORTAL_ROBOT || d->kind==KIND_MINI || d->kind==KIND_FULL || (d->kind >= KIND_PORTAL_INVERT && d->kind <= KIND_PORTAL_UFO)
            || (d->kind == KIND_SPEED_HALF || (d->kind >= KIND_SPEED_1 && d->kind <= KIND_SPEED_3)))
            events[count++] = (t_event){box.x - p->size,
                box.y + box.height / 2, d->kind};
    }
    qsort(events, count, sizeof *events, by_x);
    for (size_t i = 0; i < count && events[i].x <= start->x; i++)
    {
        t_kind kind = events[i].kind;

        if (events[i].x > x)
        {
            time += (events[i].x - x) / screen_pos_x(p->speed);
            x = events[i].x;
        }
        if(kind==KIND_MINI || kind==KIND_FULL){p->mini=kind==KIND_MINI;p->size=p->base_size*(p->mini?.6:1);}
        else if (kind == KIND_PORTAL_ROBOT) set_mode(p,MODE_ROBOT,0);
        else if (kind >= KIND_SPEED_1)
            p->speed = kind == KIND_SPEED_HALF ? SPEED_HALF : kind == KIND_SPEED_1 ? SPEED_1
                : kind == KIND_SPEED_2 ? SPEED_2 : SPEED_3;
        else if (kind >= KIND_PORTAL_CUBE)
            set_mode(p, MODE_CUBE + (kind - KIND_PORTAL_CUBE),
                events[i].center);
        else
            p->grav = kind == KIND_PORTAL_INVERT ? -1 : 1;
    }
    free(events);
    if (start->x > x)
        time += (start->x - x) / screen_pos_x(p->speed);
    p->x = start->x;
    p->y = start->y + start->h - p->size;
    p->prev_x = p->x;
    p->prev_y = p->y;
    p->vy = 0;
    p->on_ground = 0;
    return (time);
}

// The music preview and StartPos use the same piecewise linear timeline.
typedef struct speed_segment {
    double x,time,speed;
    int index;
} Segment;

static int compare_segment(const void *a,const void *b){
    const Segment *u=a,*v=b;
    return u->x<v->x?-1:u->x>v->x?1:u->index-v->index;
}
static Segment *timeline(t_lvl *l,double size){
    if(l->segments && l->segment_speed==l->start_speed && l->segment_size==size)return l->segments;
    free(l->segments);
    int n=1;
    for(size_t i=0;i<l->nb_obj;i++){
        t_kind k=obj_def(l->objs[i]->type)->kind;
        if(k==KIND_SPEED_HALF || (k>=KIND_SPEED_1 && k<=KIND_SPEED_3))n++;
    }
    Segment *v=l->segments=malloc(n*sizeof *v);
    if(!v)return NULL;
    v[0]=(Segment){PLAYER_SCREEN_X,0,screen_pos_x(speed_value(l->start_speed)),0};
    n=1;
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        t_kind k=obj_def(o->type)->kind;
        if(k!=KIND_SPEED_HALF && (k<KIND_SPEED_1 || k>KIND_SPEED_3))continue;
        double x=obj_hit_rect(o->type,o->x,o->y,o->w,o->rot).x-size;
        if(x>PLAYER_SCREEN_X)v[n++]=(Segment){x,0,screen_pos_x(speed_value(k==KIND_SPEED_HALF?3:k-KIND_SPEED_1)),(int)i};
    }
    qsort(v,n,sizeof *v,compare_segment);
    int used=1;
    for(int i=1;i<n;i++){
        Segment *prev=v+used-1;
        if(v[i].x==prev->x)continue;
        v[i].time=prev->time+(v[i].x-prev->x)/prev->speed;
        v[used++]=v[i];
    }
    l->segment_count=used;l->segment_speed=l->start_speed;l->segment_size=size;
    return v;
}

double x_at_time(t_lvl *l,double size,double time){
    Segment *v=timeline(l,size);
    if(!v)return PLAYER_SCREEN_X;
    int lo=0,hi=l->segment_count;
    while(lo+1<hi){
        int mid=(lo+hi)/2;
        if(v[mid].time<=time)lo=mid;else hi=mid;
    }
    return v[lo].x+(time-v[lo].time)*v[lo].speed;
}
double time_at_x(t_lvl *l,double size,double x){
    Segment *v=timeline(l,size);
    if(!v || x<=PLAYER_SCREEN_X)return 0;
    int lo=0,hi=l->segment_count;
    while(lo+1<hi){
        int mid=(lo+hi)/2;
        if(v[mid].x<=x)lo=mid;else hi=mid;
    }
    return v[lo].time+(x-v[lo].x)/v[lo].speed;
}
