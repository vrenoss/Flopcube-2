#include "app.h"

# define HISTORY 100

typedef struct s_snap
{
    t_obj               *objs;
    size_t              count;
    Color               bg;
    char                music[MUSIC_NAME];
    unsigned long long  hash;
} t_snap;

// g_states[g_now] est l'etat affiche
static t_snap g_states[HISTORY];
static int g_count;
static int g_now;

static int take(t_snap *s, const t_lvl *lvl)
{
    s->objs = malloc((lvl->nb_obj + 1) * sizeof *s->objs);
    if (!s->objs)
        return (0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
        s->objs[i] = *lvl->objs[i];
    s->count = lvl->nb_obj;
    s->bg = lvl->bg;
    TextCopy(s->music, lvl->music);
    s->hash = lvl_hash(lvl);
    return (1);
}

void history_reset(t_app *app)
{
    while (g_count)
        free(g_states[--g_count].objs);
    g_now = 0;
    g_count = take(&g_states[0], app->lvl);
}

// une etape par geste : on attend que la souris soit relachee
void history_update(t_app *app)
{
    t_snap s;

    if (!g_count || IsMouseButtonDown(MOUSE_BUTTON_LEFT)
        || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)
        || lvl_hash(app->lvl) == g_states[g_now].hash || !take(&s, app->lvl))
        return ;
    while (g_count > g_now + 1)
        free(g_states[--g_count].objs);
    if (g_count == HISTORY)
    {
        free(g_states[0].objs);
        for (int i = 1; i < HISTORY; i++)
            g_states[i - 1] = g_states[i];
        g_count--;
    }
    g_states[g_count] = s;
    g_now = g_count++;
}

void history_step(t_app *app, int redo)
{
    int next = g_now + (redo ? 1 : -1);
    t_lvl *lvl = app->lvl;

    if (next < 0 || next >= g_count)
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        free(lvl->objs[i]);
    lvl->nb_obj = 0;
    for (size_t i = 0; i < g_states[next].count; i++)
    {
        t_obj *o = malloc(sizeof *o);

        if (!o)
            break ;
        *o = g_states[next].objs[i];
        o->selected = 0;
        add_obj(o, lvl);
    }
    lvl->bg = g_states[next].bg;
    TextCopy(lvl->music, g_states[next].music);
    g_now = next;
}
