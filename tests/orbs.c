#include "collision.h"
#include "effects.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const double b = screen_pos_x(100);
    t_lvl *l = create_lvl("orbs");
    add_obj(create_obj(6*b, GROUND_Y-4*b, b, OBJ_ORB_GREEN, 0), l);
    add_obj(create_obj(9*b, GROUND_Y-4*b, b, OBJ_ORB_BLACK, 0), l);
    assert(save_lvl(l,"tests/orbs.lvl"));
    free_lvl(l);
    l = load_lvl("tests/orbs.lvl");
    assert(l && l->nb_obj == 2 && l->objs[0]->type == OBJ_ORB_GREEN
        && l->objs[1]->type == OBJ_ORB_BLACK);
    remove("tests/orbs.lvl");
    for (int i=0; i<2; ++i)
    for (int g=-1; g<=1; g+=2)
    for (int m=0; m<=MODE_UFO; ++m)
    {
        t_obj *o = l->objs[i];
        o->used = 0;
        t_player *p = create_player(o->x,o->y,b);
        p->grav = g;
        p->mode = (t_mode)m;
        check_collisions(p,l);
        assert(!o->used && p->grav == g && p->vy == 0);
        p->buffer = 1;
        check_collisions(p,l);
        assert(!p->dead && p->mode == (t_mode)m);
        if (m == MODE_WAVE && i)
            assert(!o->used && p->grav == g && p->vy == 0);
        else
        {
            assert(o->used && !p->buffer && p->grav == (i ? g : -g));
            assert(p->vy * g > 0);
            p->vy = 0;
            p->buffer = 1;
            check_collisions(p,l);
            assert(p->buffer && p->vy == 0 && p->grav == (i ? g : -g));
        }
        free(p);
    }
    free_lvl(l);
    fx_reset();
    for (int i=0; i<2000; ++i)
    {
        if (i<100) fx_trigger(KIND_ORB_GREEN,(Rectangle){0,0,80,80},b);
        fx_tick();
    }
    fx_reset();
    puts("20 orb cases, saves and particle stress OK");
}
