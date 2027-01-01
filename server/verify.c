#include "app.h"
#include <stdio.h>
#include <string.h>

// One input byte per fixed physics step. No window, audio or user input.
int main(int argc, char **argv)
{
    int ranked=argc==4 && !strcmp(argv[3],"rank");
    if (argc != 3 && !ranked) return 2;
    t_lvl *l = load_lvl(argv[1]);
    FILE *f = fopen(argv[2],"rb");
    if (!l || !f || !l->nb_obj || find_startpos(l)) return 2;
    double end = 0;
    for (size_t i=0;i<l->nb_obj;i++)
        if (l->objs[i]->x>end) end=l->objs[i]->x;
    end += SCREEN_X/2;
    t_player *p=create_player(0,0,screen_pos_y(100));
    reset_player(p);
    p->speed=speed_value(l->start_speed);
    if(l->start_mode!=MODE_CUBE){
        set_mode(p,l->start_mode,p->y+p->size/2);
        p->on_ground=1;
    }
    scene_reset(l);
    int key;
    while ((key=fgetc(f))!=EOF){
        if(key>1) return 2;
        move_forward(p,screen_pos_x(p->speed)*(1.0/PHYSICS_HZ));
        update_physics(p);
        if(key && !p->held) p->buffer=1;
        if(!key) p->buffer=0;
        p->held=key;
        check_collisions(p,l);
        if(p->dead){
            if(!ranked || fgetc(f)!=EOF)return 1;
            int progress=(int)(100*(p->x-PLAYER_SCREEN_X)/(end-PLAYER_SCREEN_X));
            printf("%d\n",progress<100?progress:99);
            return 0;
        }
        update_rotation(p);
        if(p->held) player_jump(p);
        if(p->x>end){
            if(fgetc(f)!=EOF)return 1;
            if(ranked)puts("100");
            return 0;
        }
    }
    return 1;
}
