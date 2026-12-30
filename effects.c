#include "effects.h"
#include <math.h>

#define CAP 384
#define LIME_ORB (Color){71,246,128,255}
#define INK (Color){12,11,26,255}
#define VIOLET_EDGE (Color){191,165,255,255}

typedef struct {
    Vector2 pos, vel;
    float age, life, size, gravity;
    Color tint;
    int ring;
} Spark;

static Spark pool[CAP];
static int count, ticks;
static unsigned seed;

static float random_unit(void)
{
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) / 16777216.0f;
}

void fx_reset(void)
{
    count = ticks = 0;
    seed = 41;
}

static void emit(Vector2 pos, Vector2 vel, float size, Color tint,
    float life, float gravity, int ring)
{
    if (count < CAP)
        pool[count++] = (Spark){pos,vel,0,life,size,gravity,tint,ring};
}

void fx_tick(void)
{
    const float dt = 1.0f / PHYSICS_HZ;
    ticks = (ticks + 1) % PHYSICS_HZ;
    for (int i = count - 1; i >= 0; --i)
    {
        Spark *s = &pool[i];
        s->age += dt;
        if (s->age >= s->life)
        {
            *s = pool[--count];
            continue;
        }
        s->vel.y += s->gravity * dt;
        s->pos.x += s->vel.x * dt;
        s->pos.y += s->vel.y * dt;
    }
}

static void burst(Vector2 c, float b, Color color, int n)
{
    emit(c, (Vector2){0}, b, color, 0.26f, 0, 1);
    for (int i = 0; i < n; i++)
    {
        float a = 2*PI*(i + random_unit())/n;
        float v = b*(2 + random_unit()*5);
        emit(c, (Vector2){v*cosf(a),v*sinf(a)}, b*(0.04f+0.09f*random_unit()),
            i%4 ? color : WHITE, 0.18f+0.24f*random_unit(), 0, 0);
    }
}

void fx_trigger(t_kind kind, Rectangle box, float b)
{
    Color tint = SKYBLUE;
    if (kind == KIND_ORB_RED || kind == KIND_PAD_RED) tint = RED;
    else if (kind == KIND_ORB_PURPLE || kind == KIND_PAD_PURPLE) tint = VIOLET;
    else if (kind == KIND_ORB_GREEN) tint = LIME_ORB;
    else if (kind == KIND_ORB_BLACK) tint = VIOLET_EDGE;
    else if (kind == KIND_ORB_YELLOW || kind == KIND_PAD_YELLOW) tint = GOLD;
    Vector2 center = {box.x + box.width/2, box.y + box.height/2};
    burst(center, b, tint, 18);
}

void fx_player(const t_player *p, int was_grounded)
{
    float b = p->size;
    Vector2 at = {p->x + b/2, p->y + b/2};
    if (p->dead)
    {
        burst(at, b*1.35f, GOLD, 42);
        return;
    }
    int ground = p->on_ground && (p->mode == MODE_CUBE || p->mode == MODE_BALL);
    if (ground)
        at.y += p->grav*b*0.46f;
    if (ground && !was_grounded)
        for (int i=0; i<8; i++)
            emit(at, (Vector2){(random_unit()-0.5f)*6*b,-p->grav*b*(1+random_unit()*2)},
                b*0.085f, WHITE, 0.2f, p->grav*b*15, 0);
    if (ticks % (ground ? 24 : 12)) return;
    at.x -= b*(p->mode == MODE_WAVE ? 0.12f : 0.40f);
    Color color = p->mode == MODE_SHIP ? ORANGE :
        p->mode == MODE_WAVE ? SKYBLUE : ground ? WHITE : GOLD;
    float vy = ground ? -p->grav*random_unit()*2 : (random_unit()-0.5f)*2;
    emit(at, (Vector2){-b*(1+random_unit()*2),b*vy}, b*(0.045f+random_unit()*0.06f),
        color, 0.10f+random_unit()*0.10f, 0, 0);
}

void fx_draw(void)
{
    for (int i=0; i<count; i++)
    {
        Spark s = pool[i];
        float f = 1-s.age/s.life;
        float size = s.size * (0.25f+0.75f*f);
        if (s.ring)
        {
            float r=s.size*(1.15f-0.8f*f);
            DrawRing(s.pos, r, r+size*0.055f, 0, 360, 48, Fade(s.tint,f));
        }
        else
            DrawRectanglePro((Rectangle){s.pos.x,s.pos.y,size,size},
                (Vector2){size/2,size/2}, s.age*240+i*17, Fade(s.tint,f*0.87f));
    }
}

// Le motif central distingue les deux orbes meme sans couleur.
void draw_special_orb(t_kind kind, Rectangle box, float alpha, int rot)
{
    int green = kind == KIND_ORB_GREEN;
    Vector2 c = {box.x+box.width/2, box.y+box.height/2};
    float b = box.width;
    Color edge = green ? LIME_ORB : VIOLET_EDGE;
    Color mark = Fade(green ? INK : WHITE,alpha);
    DrawCircleV(c,b*0.47f,Fade(edge,alpha*0.16f));
    DrawRing(c,0.418f*b,0.443f*b,0,360,48,Fade(edge,alpha));
    DrawCircleV(c,b*0.355f,Fade(WHITE,alpha));
    DrawCircleV(c,b*0.323f,Fade(green ? LIME_ORB : INK,alpha));
    for (int i=0; i<2; ++i)
    {
        Vector2 v[3];
        for (int j=0; j<3; ++j)
        {
            float x=(j-1)*0.15f, y=(i ? 0.055f : -0.115f)+(j==1 ? 0.11f : 0);
            if (green && !i) y=-y-0.18f;
            for (int k=0;k<(rot & OBJ_ROT_MASK);k++)
            {
                float old=x;
                x=-y;
                y=old;
            }
            v[j]=(Vector2){c.x+b*x*(rot&OBJ_FLIP_X?-1:1),c.y+b*y*(rot&OBJ_FLIP_Y?-1:1)};
        }
        DrawLineEx(v[0],v[1],b*0.056f,mark);
        DrawLineEx(v[1],v[2],b*0.056f,mark);
    }
}
