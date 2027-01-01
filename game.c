#include "community.h"
#include "effects.h"
#include "app.h"

#define PHYSICS_DT (1.0 / PHYSICS_HZ)

// les pads, orbs et portails redeviennent utilisables
static void reset_objs(t_lvl *lvl)
{
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->used = 0;
}

void clear_checkpoints(t_app *app)
{
    while (app->nb_cps)
        free(app->cps[--app->nb_cps].used);
}

static int saved_run(t_app *app)    // un test depuis l'editeur ne compte pas
{
    return ((app->back == SELECT || app->back == COMMUNITY) && !app->assisted);
}

static void new_attempt(t_app *app)
{
    app->attempt++;
    if (!saved_run(app))
        return ;
    app->stats.attempts++;
    stats_save(app->lvl_path, &app->stats);

}

// lance la musique exactement a l'instant ou en est le joueur
static void sync_music(t_app *app)
{
    music_start(app->lvl->music);
    music_seek(app->lvl->music_offset + app->level_time);
    app->skip_frame = 1;    // le temps passe a chercher ne compte pas
}

// debut de l'essai : depart du niveau, ou startpos le plus loin
static void spawn(t_app *app)
{
    t_obj *start = find_startpos(app->lvl);

    fx_reset();
    community_restart();
    reset_player(app->player);
    app->assisted=app->player->noclip=app->noclip;
    app->ticks=app->unsafe_ticks=0;
    scene_reset(app->lvl);
    reset_objs(app->lvl);
    reset_camera(app);
    app->startpos = start != NULL;
    app->level_time = 0;
    app->player->speed = speed_value(app->lvl->start_speed);
    if (app->lvl->start_mode != MODE_CUBE)
    {
        set_mode(app->player, app->lvl->start_mode,
            app->player->y + app->player->size / 2);
        app->player->on_ground = 1;
        snap_camera(app);
    }
    if (!start)
        return ;
    app->level_time = apply_startpos(app->player, app->lvl, start);
    // Reconstruct earlier triggers using the same speed-portal assumption as StartPos.
    if(app->level_time>0 && app->level_time<1800){
        double size=app->player->base_size;
        for(int tick=1;tick<=app->level_time*PHYSICS_HZ;tick++)
            scene_step(app->lvl,x_at_time(app->lvl,size,tick*PHYSICS_DT)+size*.5);
    }
    snap_camera(app);
}

static void restart(t_app *app)
{
    clear_checkpoints(app);
    spawn(app);
    app->accumulator = 0;
    app->done = 0;
    app->paused = 0;
    app->new_best = 0;
    new_attempt(app);
    sync_music(app);
}

void start_play(t_app *app, t_screen back)
{
    double end = 0;

    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        if (app->lvl->objs[i]->type != OBJ_STARTPOS
            && app->lvl->objs[i]->x > end)
            end = app->lvl->objs[i]->x;
    app->end_x = end + SCREEN_X / 2;
    app->back = back;
    if(app->screen!=CARD) app->noclip=0;
    app->painting = 0;
    app->practice = 0;
    app->attempt = 0;
    app->screen = PLAY;
    if (back==SELECT || back==COMMUNITY)
        app->stats = stats_load(app->lvl_path, app->lvl);
    restart(app);
}

static int percent(t_app *app, double x)
{
    double length = app->end_x - PLAYER_SCREEN_X;
    double part = length > 0 ? (x - PLAYER_SCREEN_X) / length : 0;

    return (part < 0 ? 0 : part > 1 ? 100 : (int)(part * 100));
}

// garde le meilleur pourcentage ; renvoie 1 si le record normal est battu
static int record(t_app *app, int value)
{
    int *best = app->practice ? &app->stats.practice : &app->stats.best;

    if (!saved_run(app) || app->startpos || value <= *best)
        return (0);
    *best = value;
    stats_save(app->lvl_path, &app->stats);
    if(app->back==COMMUNITY)community_bests();
    if (app->practice)
        return (0);
    app->new_best = value;
    app->best_time = GetTime();
    return (1);
}

static void place_checkpoint(t_app *app)
{
    t_checkpoint *cp;
    char *used = malloc(app->lvl->nb_obj + 1);

    if (!used)
        return ;
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        used[i] = app->lvl->objs[i]->used;
    if (app->nb_cps == MAX_CHECKPOINTS)   // on oublie le plus ancien
    {
        free(app->cps[0].used);
        for (int i = 1; i < MAX_CHECKPOINTS; i++)
            app->cps[i - 1] = app->cps[i];
        app->nb_cps--;
    }
    cp = &app->cps[app->nb_cps++];
    *cp = (t_checkpoint){*app->player, used, app->cam_y, app->cam_goal,
        scene_time(app->lvl),app->level_time};
}

// apres une mort : dernier checkpoint en practice, sinon le debut
static void respawn(t_app *app)
{
    if (!app->practice)
    {
        restart(app);
        return ;
    }
    new_attempt(app);
    if (!app->nb_cps)
    {
        spawn(app);
        sync_music(app);
        return ;
    }
    t_checkpoint *cp = &app->cps[app->nb_cps - 1];

    fx_reset();
    community_restart();
    *app->player = cp->player;
    app->player->noclip=app->noclip;
    app->player->held = 0;
    app->player->buffer = 0;
    app->cam_y = cp->cam_y;
    app->cam_goal = cp->cam_goal;
    for (size_t i = 0; i < app->lvl->nb_obj; i++)
        app->lvl->objs[i]->used = cp->used[i];
    scene_restore(app->lvl,cp->tick);
    app->ticks=0;
    app->level_time = cp->time;
    sync_music(app);
}

static void physics_step(t_app *app)
{
    t_player *p = app->player;

    int was_grounded = p->on_ground;
    fx_tick();
    if (p->dead)
    {
        p->prev_x = p->x;
        p->prev_y = p->y;
        p->prev_angle = p->angle;
        if (--p->dead == 0)
            respawn(app);
        return ;
    }
    app->level_time += PHYSICS_DT;
    move_forward(p, screen_pos_x(p->speed) * PHYSICS_DT);
    update_physics(p);
    read_jump(p);
    community_record(p->held);
    p->contact=0;
    check_collisions(p, app->lvl);
    if(app->back==EDITOR){
        if(!app->ticks)app->lvl->trail_n=0;
        if(app->ticks%12==0 || p->dead)capture_trail(app->lvl,p);
    }
    app->ticks++; app->unsafe_ticks+=p->contact;
    fx_player(p, was_grounded);
    if (p->dead)
    {
        // la musique se coupe a la mort et reprend au bon endroit
        music_stop();
        // on laisse le temps de voir le nouveau record
        submit_score(app,percent(app,p->x));
        if (record(app, percent(app, p->x)))
            p->dead = PHYSICS_HZ * 3 / 2;
    }
    update_rotation(p);
    check_player_input(p);
    if (!p->dead && p->x > app->end_x)
    {
        record(app, 100);
        app->done = 1;
        community_finish(app);
        music_stop();
    }
}

static void set_pause(t_app *app, int paused)
{
    app->paused = paused;
    music_pause(paused);
}

static void centered(const char *text, int y, int size, Color color)
{
    text_draw(text, (SCREEN_X - text_width(text, size)) / 2, y, size, color);
}

static void leave_play(t_app *app)
{
    clear_checkpoints(app);
    scene_free(app->lvl);
    app->screen = app->back == VERIFY ? COMMUNITY : app->back;
}

static int menu_button(t_app *app, int y, const char *label)
{
    return (button(app, BTN_LEVEL, (Rectangle){440, y, 400, 62}, label));
}

static void pause_menu(t_app *app)
{
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.65f));
    centered(app->done ? "Level complete!" : "Pause", 80, 60, YELLOW_UI);
    if(app->assisted) centered(TextFormat("Accuracy %.2f%%   /   No points",100.0*(app->ticks-app->unsafe_ticks)/(app->ticks?app->ticks:1)),170,26,ORANGE);
    else if (app->startpos)
        centered("Startpos: no record saved", 170, 26, ORANGE);
    else if (saved_run(app))
        centered(TextFormat("Attempts: %d    Best: %d%%    Practice: %d%%",
                app->stats.attempts, app->stats.best, app->stats.practice),
            170, 26, RAYWHITE);
    else
        centered(app->back == VERIFY ? "Verification run - quit to return to Publish" : app->back == COMMUNITY ? "Community level" : "Testing from the editor: nothing is saved",
            170, 24, RAYWHITE);
    if (app->done && custom_verified(app))
    {
        centered("Verified! Server checks the replay on publication.",204,18,GREEN);
        if (menu_button(app,386,"Publish level")){
            custom_publish(app);
            return;
        }
    }
    if (menu_button(app, 230, app->done ? "Play again" : "Resume"))
    {
        if (app->done)
            restart(app);
        else
            set_pause(app, 0);
    }
    else if (!app->noclip && app->back != VERIFY && menu_button(app, 308,
            app->practice ? "Normal mode" : "Practice mode"))
    {
        app->practice = !app->practice;
        restart(app);
    }
    else if (!app->done && menu_button(app, 386, "Restart"))
        restart(app);
    else if (menu_button(app, 464, app->back == VERIFY ? "Back to Publish" : "Quit")
        || (app->done && IsKeyPressed(KEY_ESCAPE)))
        leave_play(app);
}

static void draw_checkpoints(t_app *app)
{
    for (int i = 0; i < app->nb_cps; i++)
    {
        t_player *p = &app->cps[i].player;
        Vector2 c = {p->x + p->size / 2, p->y + p->size / 2};

        DrawPoly(c, 4, 16, 0, Fade(GREEN, 0.85f));
        DrawPolyLinesEx(c, 4, 16, 0, 3, RAYWHITE);
    }
}

static void hud(t_app *app, double player_x)
{
    int value = app->done ? 100 : percent(app, player_x);

    DrawRectangle(390, 16, 500, 14, Fade(BLACK, 0.5f));
    DrawRectangle(392, 18, 496 * value / 100, 10,
        app->practice ? GREEN : YELLOW_UI);
    text_draw(TextFormat("%d%%", value), 902, 8, 26, RAYWHITE);
    text_draw(TextFormat("Attempt %d", app->attempt), 20, 36, 28, RAYWHITE);
    if (app->practice)
    {
        DrawRectangle(360, 36, 560, 30, Fade(BLACK, 0.65f));
        centered("Practice    C: place checkpoint    X: remove",
            40, 20, GREEN);
    }
}

void play_screen(t_app *app)
{
    t_player *p = app->player;
    double frame_time = GetFrameTime();

    if (app->skip_frame)
    {
        frame_time = 0;
        app->skip_frame = 0;
    }
    if (!app->done && !p->dead && app->back!=VERIFY && action_pressed(ACT_NOCLIP))
    {
        app->noclip = !app->noclip;
        p->noclip = app->noclip;
        app->assisted = 1;
    }
    if (IsKeyPressed(KEY_ESCAPE) && !app->done)
        set_pause(app, !app->paused);
    if (!app->paused && !app->done)
    {
        if (action_pressed(ACT_RESPAWN))
        {
            app->new_best = 0;
            app->accumulator = 0;
            respawn(app);
            frame_time = 0;
        }
        else if (app->practice && !p->dead && action_pressed(ACT_CHECKPOINT))
            place_checkpoint(app);
        if (app->practice && app->nb_cps && action_pressed(ACT_UNCHECKPOINT))
            free(app->cps[--app->nb_cps].used);
        app->accumulator += frame_time > 0.25 ? 0.25 : frame_time;
        while (app->accumulator >= PHYSICS_DT && !app->done
            && !app->skip_frame)
        {
            physics_step(app);
            app->accumulator -= PHYSICS_DT;
        }
        if (app->accumulator < 0)     // restart() l'a remis a zero
            app->accumulator = 0;
    }
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    double alpha = app->done ? 1 : app->accumulator / PHYSICS_DT;
    double player_x = p->prev_x + (p->x - p->prev_x) * alpha;
    double player_y = p->prev_y + (p->y - p->prev_y) * alpha;
    Camera2D camera = play_camera(app, player_x, player_y,
            app->paused ? 0 : frame_time);

    Color tint=scene_color(app->lvl,player_x+p->size/2);
    DrawRectangle(0,0,SCREEN_X,SCREEN_Y,tint);
    draw_background(app,player_x,tint);
    BeginMode2D(camera);
    draw_bounds(app, player_x);
    double left=player_x-PLAYER_SCREEN_X;
    t_lvl view=nearby(app->lvl,left,left+SCREEN_X,1);
    size_t visible=0;
    for(size_t i=0;i<view.nb_obj;i++){
        t_obj *o=view.objs[i];
        if(o->y+3*o->w>=app->cam_y-GROUND_Y && o->y-2*o->w<=app->cam_y-GROUND_Y+SCREEN_Y)
            view.objs[visible++]=o;
    }
    view.nb_obj=visible;
    draw_pass(&view,&app->assets,0,app->level_time);
    draw_checkpoints(app);
    fx_draw();
    if (!p->dead)
        draw_player(p, &app->assets, alpha);
    draw_pass(&view,&app->assets,1,app->level_time);
    if (app->hitboxes)
        draw_hitboxes(p, &view, alpha);
    EndMode2D();
    if (show_fps()) DrawFPS(10, 10);
    hud(app, player_x);
    if(app->assisted)
        text_draw(TextFormat("NOCLIP %s   Accuracy %.2f%%   /   Unranked",app->noclip?"ON":"OFF",100.0*(app->ticks-app->unsafe_ticks)/(app->ticks?app->ticks:1)),24,115,25,YELLOW_UI);
    // a la fin du niveau, le record s'affiche seul avant le menu
    if (app->new_best && GetTime() - app->best_time > 1.5)
        app->new_best = 0;
    if (app->paused || (app->done && !app->new_best))
        pause_menu(app);
    else if (app->new_best)
        draw_new_best(app->new_best, GetTime() - app->best_time, 260);
}
