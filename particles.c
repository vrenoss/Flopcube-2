#include "particles.h"
#include <math.h>

# define MAX_PARTICLES 600

typedef struct s_part
{
    Vector2 pos;
    Vector2 vel;
    Color   color;
    float   life;
    float   total;
    float   size;
} t_part;

static t_part g_parts[MAX_PARTICLES];
static int g_next;      // les plus vieux sont remplaces

void particles_reset(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
        g_parts[i].life = 0;
}

void particles_add(Vector2 pos, Vector2 vel, Color color, float life)
{
    g_parts[g_next] = (t_part){pos, vel, color, life, life,
        GetRandomValue(4, 10)};
    g_next = (g_next + 1) % MAX_PARTICLES;
}

void particles_burst(Vector2 pos, Color color, int n, float speed, float life)
{
    for (int i = 0; i < n; i++)
    {
        float a = GetRandomValue(0, 359) * DEG2RAD;
        float v = speed * GetRandomValue(30, 100) / 100.0f;

        particles_add(pos, (Vector2){cosf(a) * v, sinf(a) * v}, color, life);
    }
}

void particles_update(float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        t_part *p = &g_parts[i];

        if (p->life <= 0)
            continue ;
        p->life -= dt;
        p->vel.y += 600 * dt;
        p->pos.x += p->vel.x * dt;
        p->pos.y += p->vel.y * dt;
    }
}

// ils retrecissent et s'effacent en vieillissant
void particles_draw(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const t_part *p = &g_parts[i];

        if (p->life <= 0)
            continue ;
        float k = p->life / p->total;
        float s = p->size * (0.4f + 0.6f * k);

        DrawRectangleV((Vector2){p->pos.x - s / 2, p->pos.y - s / 2},
            (Vector2){s, s}, Fade(p->color, k));
    }
}
