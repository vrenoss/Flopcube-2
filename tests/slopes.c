#include "collision.h"
#include "slope.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static void step(t_player *p,t_lvl *l)
{
    move_forward(p, screen_pos_x(p->speed) / PHYSICS_HZ);
    update_physics(p);
    check_collisions(p,l);
    update_rotation(p);
}

static void run(int mode,int grav,int wide,int down,double speed)
{
    double b=screen_pos_x(100), base=GROUND_Y-(grav<0 ? 6*b : 0);
    t_lvl *l=create_lvl("test");
    int rot=wide ? (grav<0 ? 2 : 0) : (grav<0 ? 3-down : down);
    t_type type=wide ? ((down != (grav<0)) ? OBJ_SLOPE_MIRROR : OBJ_SLOPE_LONG) : OBJ_SLOPE;
    double y=base-(grav>0 ? b : 0);
    add_obj(create_obj((3+(wide && grav<0))*b,y,b,type,rot),l);
    for(int i=0;i<4;i++)
        add_obj(create_obj((down ? i-1 : i+4+wide)*b,y,b,OBJ_BLOCK1,0),l);
    t_player *p=create_player(0,y-down*grav*b,b);
    p->grav=grav;
    p->mode=mode;
    p->speed=speed;
    if(grav<0) p->ceil_y=base;
    int hits=0, launched=0, airborne=0;
    while(p->x<7*b && !p->dead)
    {
        step(p,l);
        if(down && !p->on_ground && p->vy*grav>0)airborne++;
        if(p->slope)
        {
            assert(p->on_ground);
            hits++;
        }
        else if(hits && p->vy*grav<0) launched=1;
    }
    if(mode==MODE_WAVE) assert(p->dead);
    else if(p->dead || (down && airborne<2) || (!down && hits<35*(1+wide)) || (!down && !launched))
    {
        fprintf(stderr,"mode=%d grav=%d wide=%d down=%d speed=%.1f x=%.2f hits=%d dead=%d launch=%d\n",mode,grav,wide,down,speed,p->x/b,hits,p->dead,launched);
        exit(1);
    }
    free(p);
    free_lvl(l);
}

static void controls(int mode, double speed)
{
    double b=screen_pos_x(100);
    t_lvl *l=create_lvl("controls");
    add_obj(create_obj(3*b,GROUND_Y-b,b,OBJ_SLOPE,0),l);
    t_player *p=create_player(0,GROUND_Y-b,b);
    p->speed=speed;
    p->mode=mode;
    while(p->x<3*b && !p->dead) step(p,l);
    assert(p->slope && !p->dead);
    p->held=p->buffer=1;
    player_jump(p);
    for(int i=0;i<60 && !p->dead;i++) step(p,l);
    if(p->dead) fprintf(stderr,"death in mode %d\n",mode);
    assert(!p->dead && !p->slope && p->y<GROUND_Y-2*b);
    assert(p->grav==(mode==MODE_BALL ? -1 : 1));
    free(p);
    free_lvl(l);
}

static void wave(void)
{
    double b=screen_pos_x(100);
    t_lvl *l=create_lvl("wave");
    add_obj(create_obj(0,GROUND_Y-b,b,OBJ_SLOPE,0),l);
    t_player *p=create_player(-0.25*b,GROUND_Y-1.25*b,b);
    p->mode=MODE_WAVE;
    check_collisions(p,l);
    assert(!p->dead);
    p->x=0.25*b;
    p->y=GROUND_Y-b;
    check_collisions(p,l);
    assert(p->dead);
    free(p);
    free_lvl(l);
}

static void chain(int mode, int grav, int down, int reverse, double speed)
{
    double b = screen_pos_x(100), base = GROUND_Y - (grav < 0 ? 14*b : 0);
    t_lvl *l = create_lvl("chain");
    const int widths[] = {2,2,1,1,2};
    const int heights[] = {1,1,1,2,1};
    double x = 3*b, h = down ? 6*b : 0;
    for (int i=0; i<5; i++)
    {
        int w=widths[i], z=heights[i];
        double lo = down ? h-z*b : h;
        int orientation = z==2 ? 1|OBJ_FLIP_X : 0;
        if (down) orientation ^= OBJ_FLIP_X;
        if (grav<0) orientation ^= OBJ_FLIP_Y;
        double y = grav>0 ? base-lo-z*b : base+lo;
        add_obj(create_obj(x,y,b,w==2||z==2?OBJ_SLOPE_LONG:OBJ_SLOPE,orientation),l);
        x+=w*b;
        h += (down?-1:1)*z*b;
    }
    if (down)
        for(int i=0;i<3;i++)
            add_obj(create_obj(i*b,grav>0?base-6*b:base+5*b,b,OBJ_BLOCK1,0),l);
    if(reverse)
        for(size_t i=0;i<l->nb_obj/2;i++){
            t_obj *o=l->objs[i];l->objs[i]=l->objs[l->nb_obj-1-i];l->objs[l->nb_obj-1-i]=o;
        }
    t_player *p=create_player(0,grav>0?base-b-(down?6*b:0):base+(down?6*b:0),b);
    p->grav=grav; p->mode=mode; p->speed=speed;
    if(grav<0) p->ceil_y=base;
    int seen=0, contacts=0, gap=0;
    while(p->x<x && !p->dead){
        double previous=p->y;
        step(p,l);
        if(p->slope){seen=1;contacts++;}
        else if(seen && p->x+b/2<x-b/2) gap++;
        if(seen && p->slope) assert(fabs(p->y-previous)<4*screen_pos_x(speed)/PHYSICS_HZ);
    }
    if(p->dead || (!down && (contacts<100 || gap>0))){
        fprintf(stderr,"chain: mode %d grav %d down %d reverse %d speed %.1f x %.3f contacts %d gap %d dead %d\n",mode,grav,down,reverse,speed,p->x/b,contacts,gap,p->dead);exit(1);
    }
    free(p);free_lvl(l);
}

static void flips(void)
{
    double b=screen_pos_x(100);
    t_lvl *l=create_lvl("flips");
    for(int t=0;t<OBJ_COUNT;t++)
        for(int r=0;r<16;r++)
            add_obj(create_obj(2*b,GROUND_Y-3*b,b,t,r),l);
    assert(save_lvl(l,"tests/flips.lvl"));
    t_lvl *loaded=load_lvl("tests/flips.lvl");
    assert(loaded && loaded->nb_obj==l->nb_obj);
    assert(lvl_hash(loaded)==lvl_hash(l));
    for(size_t i=0;i<l->nb_obj;i++)
        assert(loaded->objs[i]->rot==l->objs[i]->rot && loaded->objs[i]->type==l->objs[i]->type);
    Rectangle slab=obj_hit_rect(OBJ_SLAB,0,0,b,OBJ_FLIP_Y);
    assert(fabs(slab.y)<0.001 && fabs(slab.height-b/2)<0.001);
    for(int r=0;r<16;r++){
        assert(obj_rotate(obj_rotate(r,1),3)==r);
        Rectangle box=obj_rect(0,0,b,obj_def(OBJ_SLOPE_LONG)->img,r);
        Slope a=slope_shape(box,OBJ_SLOPE_LONG,r);
        Slope mirror=slope_shape(box,OBJ_SLOPE_LONG,r^OBJ_FLIP_X);
        assert(a.side==mirror.side && fabs(a.gradient+mirror.gradient)<0.001);
    }
    remove("tests/flips.lvl"); free_lvl(loaded); free_lvl(l);
}

int main(void)
{
    double speeds[]={SPEED_1,SPEED_2,SPEED_3};
    for(int m=0;m<=MODE_UFO;m++)
        for(int g=-1;g<=1;g+=2)
            for(int w=0;w<2;w++)
                for(int d=0;d<2;d++)
                    for(int i=0;i<3;i++)
                        run(m,g,w,d,speeds[i]);
    wave();
    for(int m=0;m<=MODE_UFO;m++) if(m!=MODE_WAVE)
        for(int i=0;i<3;i++) controls(m,speeds[i]);
    flips();
    for(int m=0;m<=MODE_UFO;m++) if(m!=MODE_WAVE)
        for(int g=-1;g<=1;g+=2) for(int d=0;d<2;d++)
            for(int r=0;r<2;r++) for(int i=0;i<3;i++) chain(m,g,d,r,speeds[i]);
    t_lvl *legacy = load_lvl("tests/fixtures/Pentes.lvl");
    assert(legacy && legacy->nb_obj == 16);
    free_lvl(legacy);
    t_lvl *demo = load_lvl("tests/fixtures/Jonctions.lvl");
    assert(demo && demo->nb_obj == 8);
    for(int m=0;m<=MODE_UFO;m++) if(m!=MODE_WAVE)
        for(int i=0;i<3;i++)
        {
            double b=screen_pos_x(100);
            t_player *p=create_player(PLAYER_SCREEN_X,GROUND_Y-b,b);
            p->mode=m; p->speed=speeds[i];
            while(p->x<27*b && !p->dead) step(p,demo);
            assert(!p->dead);
            free(p);
        }
    free_lvl(demo);
    puts("120 isolated + 96 chain + 12 demo trajectories OK, flips and saves OK");
    return 0;
}
