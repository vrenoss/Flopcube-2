#include "app.h"

# define HISTORY 100

typedef struct s_snap
{
    t_obj               *objs;
    size_t              count;
    Color               bg;
    int speed,mode;
    float offset;
    char                music[MUSIC_NAME];
    unsigned long long  hash;
} t_snap;

// g_states[g_now] est l'etat affiche
static t_snap g_states[HISTORY];
static int g_count;
static int g_now;

static void discard(t_snap *s){
    for(size_t i=0;i<s->count;i++)groups_release(s->objs+i);
    free(s->objs);
}

static int take(t_snap *s, const t_lvl *lvl)
{
    s->objs = malloc((lvl->nb_obj + 1) * sizeof *s->objs);
    if (!s->objs)
        return (0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
        { s->objs[i] = *lvl->objs[i]; groups_retain(s->objs+i); }
    s->count = lvl->nb_obj;
    s->bg = lvl->bg;
    s->speed=lvl->start_speed;s->mode=lvl->start_mode;s->offset=lvl->music_offset;
    TextCopy(s->music, lvl->music);
    s->hash = lvl_hash(lvl);
    return (1);
}

void history_reset(t_app *app)
{
    while (g_count)
        discard(&g_states[--g_count]);
    app->lvl->dirty=0;
    g_now = 0;
    g_count = take(&g_states[0], app->lvl);
}

// une etape par geste : on attend que la souris soit relachee
void history_update(t_app *app)
{
    t_snap s;

    if (!app->lvl->dirty || !g_count || IsMouseButtonDown(MOUSE_BUTTON_LEFT)
        || IsMouseButtonDown(MOUSE_BUTTON_RIGHT))return;
    app->lvl->dirty=0;
    if (lvl_hash(app->lvl) == g_states[g_now].hash || !take(&s, app->lvl))
        return ;
    while (g_count > g_now + 1)
        discard(&g_states[--g_count]);
    size_t bytes=s.count*sizeof(t_obj);
    for(int i=0;i<g_count;i++)bytes+=g_states[i].count*sizeof(t_obj);
    while (g_count && (g_count == HISTORY || bytes>96u*1024*1024))
    {
        bytes-=g_states[0].count*sizeof(t_obj);
        discard(g_states);
        for (int i = 1; i < g_count; i++)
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
    invalidate(lvl);
    for (size_t i = 0; i < lvl->nb_obj; i++)
        obj_free(lvl->objs[i]);
    lvl->nb_obj = 0;
    for (size_t i = 0; i < g_states[next].count; i++)
    {
        t_obj *o = malloc(sizeof *o);

        if (!o)
            break ;
        *o = g_states[next].objs[i];
        groups_retain(o);
        o->selected = 0;
        add_obj(o, lvl);
    }
    lvl->bg = g_states[next].bg;
    lvl->start_mode=g_states[next].mode;
    lvl->start_speed=g_states[next].speed;
    lvl->music_offset=g_states[next].offset;
    TextCopy(lvl->music, g_states[next].music);
    lvl->dirty=0;
    g_now = next;
}

int history_unsaved(t_app *a){
    if(a->lvl->dirty || !g_count)return lvl_hash(a->lvl)!=a->saved_hash;
    return g_states[g_now].hash!=a->saved_hash;
}
