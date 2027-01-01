#include "slope.h"
#include "editor_ui.h"
#include <math.h>

# define LISTEN_BTN (Rectangle){1110, 82, 160, 48}

// convertit la position de la souris en coordonnees du niveau
static Vector2 mouse_world(t_app *app)
{
    Vector2 m = GetMousePosition();

    return (Vector2){app->scroll + m.x / app->edit_zoom,
        GROUND_Y - app->scroll_y + (m.y - TOOLBAR_Y) / app->edit_zoom};
}

// vrai si la souris est sur la grille, pas sur les boutons ni la barre
static int mouse_on_grid(void)
{
    float y = GetMousePosition().y;

    // le bouton d'ecoute flotte sur la grille
    if (CheckCollisionPointRec(GetMousePosition(), LISTEN_BTN))
        return (0);
    return (y >= 70 && y < TOOLBAR_Y);
}

static int count_selected(t_lvl *lvl)
{
    if(lvl->selected_count>=0)return lvl->selected_count;
    int n = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
        n += lvl->objs[i]->selected;
    return lvl->selected_count=n;
}

static void clear_selection(t_lvl *lvl)
{
    lvl->selected_count=0;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        lvl->objs[i]->selected = 0;
}

static void delete_selection(t_lvl *lvl)
{
    invalidate(lvl);
    size_t kept = 0;

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        if (lvl->objs[i]->selected)
            obj_free(lvl->objs[i]);
        else
            lvl->objs[kept++] = lvl->objs[i];
    }
    lvl->nb_obj = kept;
}

static Rectangle zone(Vector2 a, Vector2 b)
{
    return (Rectangle){fminf(a.x, b.x), fminf(a.y, b.y),
        fabsf(a.x - b.x), fabsf(a.y - b.y)};
}

static Rectangle object_bounds(t_obj *o)
{
    return obj_rect(o->x, o->y, o->w, obj_def(o->type)->img, o->rot);
}

// Rotate the visual bounds, including long and offset sprites. The anchor
// is the centre of the base cell because obj_rect rotates around that point.
static void rotate_selection(t_lvl *lvl,int turn)
{
    invalidate(lvl);
    double left=1e20,top=1e20,right=-1e20,bottom=-1e20;
    for(size_t i=0;i<lvl->nb_obj;i++){
        t_obj *o=lvl->objs[i];
        if(!o->selected)continue;
        Rectangle r=object_bounds(o);
        left=fmin(left,r.x);top=fmin(top,r.y);
        right=fmax(right,r.x+r.width);bottom=fmax(bottom,r.y+r.height);
    }
    double cx=(left+right)/2,cy=(top+bottom)/2,sign=turn==1?1:-1;
    // Validate the entire transformation before changing any object.
    for(int pass=0;pass<2;pass++){
        for(size_t i=0;i<lvl->nb_obj;i++){
            t_obj *o=lvl->objs[i];
            if(!o->selected)continue;
            double h=o->w/2;
            double x=cx-sign*(o->y+h-cy)-h;
            double y=cy+sign*(o->x+h-cx)-h;
            if(x<-.01 || y+o->w>GROUND_Y+.01){
                celebrate("Outside level");return;
            }
            if(pass){
                o->x=fmax(0,x);o->y=fmin(y,GROUND_Y-o->w);
                o->rot=obj_rotate(o->rot,turn);
            }
        }
    }
}

// deplace la selection de (dx, dy) cases, sans sortir du niveau
static void move_selection(t_lvl *lvl, double dx, double dy)
{
    if((!dx&&!dy)||!count_selected(lvl))return;
    invalidate(lvl);
    double b = screen_pos_x(100);

    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (o->selected && (o->x + dx * b < -0.01
                || o->y + o->h + dy * b > GROUND_Y + 0.01))
            return ;
    }
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (o->selected)
        {
            o->x += dx * b;
            o->y += dy * b;
        }
    }
}

// Maj + clic : ajoute ou retire un objet. Maj + glisser : zone
static int object_hit(t_obj *o, Rectangle area)
{
    Rectangle r = object_bounds(o);
    if (obj_def(o->type)->kind == KIND_SLOPE)
        return slope_intersects(slope_shape(r, o->type, o->rot), area);
    return CheckCollisionRecs(area, r);
}

static void select_objs(t_app *app)
{
    Vector2 end = mouse_world(app);
    Rectangle r = zone(app->select_start, end);
    // en dessous de 8 pixels a l'ecran, c'est un simple clic
    int click = r.width * app->edit_zoom < 8 && r.height * app->edit_zoom < 8;

    if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
        return ;
    t_lvl *l=app->lvl;
    if(!click && !IsKeyDown(KEY_LEFT_SHIFT) && !IsKeyDown(KEY_RIGHT_SHIFT))clear_selection(l);
    t_obj *hit=NULL;
    Rectangle point={end.x,end.y,.01f,.01f};
    for(size_t i=0;i<l->nb_obj;i++){
        t_obj *o=l->objs[i];
        if(!editable(l,o)||!object_hit(o,click?point:r))continue;
        if(!click)o->selected=1;
        else if(!hit||o->z>=hit->z)hit=o;
    }
    if(hit){
        hit->selected=!hit->selected;
        if(hit->link)for(size_t i=0;i<l->nb_obj;i++){
            t_obj *o=l->objs[i];
            if(o->link==hit->link && editable(l,o))o->selected=hit->selected;
        }
    }
    select_links(l);
    app->selecting = 0;
}

// clic molette maintenu : on tire le niveau avec la souris
static void drag_view(t_app *app)
{
    static Vector2 last;
    static int dragging;
    Vector2 m = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE) && mouse_on_grid())
        dragging = 1;
    else if (dragging && IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
    {
        app->scroll -= (m.x - last.x) / app->edit_zoom;
        app->scroll_y += (m.y - last.y) / app->edit_zoom;
    }
    else
        dragging = 0;
    last = m;
}

// molette : haut/bas, Maj + molette : gauche/droite, Ctrl + molette : zoom
static void move_view(t_app *app)
{
    float wheel = GetMouseWheelMove();

    if (action_down(ACT_SCROLL_RIGHT))
        app->scroll += 800 * GetFrameTime() / app->edit_zoom;
    if (action_down(ACT_SCROLL_LEFT))
        app->scroll -= 800 * GetFrameTime() / app->edit_zoom;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))
    {
        Vector2 under = mouse_world(app);
        Vector2 m = GetMousePosition();

        app->edit_zoom += wheel * 0.1f;
        app->edit_zoom = app->edit_zoom < 0.4f ? 0.4f
            : app->edit_zoom > 2.0f ? 2.0f : app->edit_zoom;
        // le point sous la souris reste en place
        app->scroll = under.x - m.x / app->edit_zoom;
        app->scroll_y = GROUND_Y - under.y
            + (m.y - TOOLBAR_Y) / app->edit_zoom;
    }
    else if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
        app->scroll -= wheel * screen_pos_x(100);
    else
        app->scroll_y += wheel * screen_pos_y(100);
    drag_view(app);
    // on ne sort pas du niveau : ni a gauche, ni sous le sol
    if (app->scroll < 0)
        app->scroll = 0;
    if (app->scroll_y < 0)
        app->scroll_y = 0;
    if (app->scroll_y > 250 * screen_pos_y(100))
        app->scroll_y = 250 * screen_pos_y(100);
}

// efface l'objet du dessus sous la souris, un seul par case et par clic
static void erase(t_app *app, Vector2 mouse, double x, double y)
{
    static double last_x;
    static double last_y;
    t_lvl *lvl = app->lvl;

    if (!IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && x == last_x && y == last_y)
        return ;
    last_x = x;
    last_y = y;
    t_lvl view=nearby(lvl,mouse.x,mouse.x,1);
    for(size_t k=view.nb_obj;k-->0;){
        t_obj *o=view.objs[k];
        size_t i=o->order;

        // l'objet sous la souris, meme decale
        if (!editable(lvl,o) || !object_hit(o, (Rectangle){mouse.x, mouse.y, 0.01f, 0.01f}))
            continue ;
        invalidate(lvl);
        obj_free(o);
        // on garde l'ordre : il donne l'ordre d'affichage
        for (size_t j = i + 1; j < lvl->nb_obj; j++)
            lvl->objs[j - 1] = lvl->objs[j];
        lvl->nb_obj--;
        return ;
    }
}

// pose ou efface un objet dans la case sous la souris
static void paint(t_app *app, int erasing)
{
    Vector2 mouse = mouse_world(app);
    double b = screen_pos_x(100);
    int col = floor(mouse.x / b);
    int row = floor((GROUND_Y - mouse.y) / b);
    double x = col * b;
    double y = GROUND_Y - (row + 1) * b;
    t_lvl *lvl = app->lvl;

    if (col < 0 || col > 6000 || row < 0 || row > 255 || !mouse_on_grid())
        return ;
    if (erasing)
    {
        erase(app, mouse, x, y);
        return ;
    }
    // on empile ; seul un objet identique dans la case est ignore
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (o->layer==(lvl->filter?lvl->filter-1:0) && fabs(o->x - x) < 1 && fabs(o->y - y) < 1
            && o->type == app->tool && o->rot == app->rot)
            return ;
    }
    t_obj *o=create_obj(x,y,b,app->tool,app->rot);
    if(o&&lvl->filter)o->layer=lvl->filter-1;
    add_obj(o,lvl);
}

// montre le sol et le plafond que donnera chaque portail de mode
static void draw_bands(t_lvl *view)
{
    double b = screen_pos_x(100);

    for (size_t i = 0; i < view->nb_obj; i++)
    {
        t_obj *o = view->objs[i];
        t_kind kind = obj_def(o->type)->kind;
        double low;
        double high;

        if (kind <= KIND_PORTAL_CUBE || kind > KIND_PORTAL_UFO)
            continue ;
        Rectangle portal=object_bounds(o);
        mode_band(MODE_CUBE + (kind - KIND_PORTAL_CUBE), portal.y+portal.height/2, b,
            &low, &high);
        DrawRectangle(o->x, low, 12 * b, 3, Fade(YELLOW_UI, 0.7f));
        DrawRectangle(o->x, high, 12 * b, 3, Fade(YELLOW_UI, 0.7f));
    }
}

// dessine en coordonnees du niveau (a l'interieur de BeginMode2D)
static void draw_grid(t_app *app)
{
    double b = screen_pos_x(100);
    double right = app->scroll + SCREEN_X / app->edit_zoom;
    double top = GROUND_Y - app->scroll_y - GROUND_Y / app->edit_zoom;

    for (double x = floor(app->scroll / b) * b; x < right; x += b)
        DrawLine(x, top, x, GROUND_Y, LIGHTGRAY);
    for (double y = GROUND_Y; y > top; y -= b)
        DrawLine(app->scroll, y, right, y, LIGHTGRAY);
    // depart du joueur
    DrawRectangleLines(PLAYER_SCREEN_X, GROUND_Y - b, b, b, RED);
}

static void ghost(t_app *app);

static void draw_level(t_app *app)
{
    Camera2D camera = {.offset = {0, TOOLBAR_Y},
        .target = {app->scroll, GROUND_Y - app->scroll_y}, .zoom = app->edit_zoom};

    BeginMode2D(camera);
    draw_grid(app);
    t_lvl *l=app->lvl;
    double right=app->scroll+SCREEN_X/app->edit_zoom;
    t_lvl view=nearby(l,app->scroll-screen_pos_x(1200),right,1);
    draw_bands(&view);
    for(size_t i=0;i<view.nb_obj;i++){
        t_obj *o=view.objs[i];
        float fade=editable(l,o)?1:.18f;
        if(o->x+3*o->w<app->scroll)continue;
        if(!IS_EVENT(o->type) && o->type!=OBJ_COLOR &&
           (o->y-2*o->w>camera.target.y || o->y+3*o->w<camera.target.y-TOOLBAR_Y/camera.zoom))continue;
        if(o->type!=OBJ_COLOR)draw_instance(o,&app->assets,fade,0);
        if(IS_EVENT(o->type)){
            DrawLine(o->x,o->y,o->x,GROUND_Y,Fade(YELLOW_UI,fade*.65f));
            text_draw(TextFormat("%d",o->target),o->x,o->y-20,18,Fade(WHITE,fade));
        }
        if (o->type == OBJ_COLOR)
        {
            DrawRectangleRec(object_bounds(o), BLACK);
            DrawRectangleRec((Rectangle){o->x+o->w*.07,o->y+o->w*.07,o->w*.86,o->w*.86},o->color);
            DrawLineEx((Vector2){o->x,o->y},(Vector2){o->x,GROUND_Y},2,o->color);
            DrawCircle(o->x+o->w*.5,o->y+o->w*.5,o->w*.23,BLACK);
            DrawCircle(o->x+o->w*.5,o->y+o->w*.5,o->w*.15,WHITE);
        }
    }
    if(app->hitboxes)draw_obj_hitboxes(&view,0);
    for(size_t i=0;i<l->trail_n;i++){
        Rectangle box=l->trail[i];
        if(box.x+box.width>=app->scroll && box.x<=right)
            DrawRectangleLinesEx(box,1.5,Fade(i%2?SKYBLUE:RED,i+2>=l->trail_n?1:.36));
    }
    for(size_t i=0;i<view.nb_obj;i++){
        t_obj *o=view.objs[i];
        if (o->selected)
            DrawRectangleLinesEx(object_bounds(o), 4, ORANGE);
    }
    if (!app->editing) ghost(app);
    if (app->selecting)
    {
        Rectangle r = zone(app->select_start, mouse_world(app));

        DrawRectangleRec(r, Fade(YELLOW_UI, 0.3f));
        DrawRectangleLinesEx(r, 2 / app->edit_zoom, YELLOW_HOVER);
    }
    EndMode2D();
    // le sol, par-dessus la grille
    DrawRectangle(0, TOOLBAR_Y, SCREEN_X, SCREEN_Y - TOOLBAR_Y, YELLOW_UI);
}

// apercu transparent de l'objet dans la case visee
static void ghost(t_app *app)
{
    Vector2 m = mouse_world(app);
    double b = screen_pos_x(100);
    double x = floor(m.x / b) * b;
    double y = GROUND_Y - (floor((GROUND_Y - m.y) / b) + 1) * b;
    const t_def *d = obj_def(app->tool);
    Rectangle r = obj_rect(x, y, b, d->img, app->rot);

    if (!mouse_on_grid() || app->selecting || x < 0 || y >= GROUND_Y)
        return ;
    draw_obj_alpha(app->tool, app->rot, x, y, b, &app->assets, 0.45f);
    DrawRectangleLinesEx(r, 2, Fade(YELLOW_UI, 0.8f));
}

int editor_unsaved(t_app *app)
{
    return history_unsaved(app);
}

static int save_level(t_app *app)
{
    MakeDirectory(CUSTOM_DIR);
    if (!save_lvl(app->lvl, TextFormat(CUSTOM_DIR "/%s.lvl", app->name)))
    {
        app->message = "Save failed";
        return (0);
    }
    app->message = "Saved";
    celebrate("SAVED!");
    app->saved_hash = lvl_hash(app->lvl);
    // si les objets ont change, l'ancien record ne vaut plus
    const char *path = TextFormat(CUSTOM_DIR "/%s.lvl", app->name);
    char copy[512];
    TextCopy(copy, path);
    t_stats stats = stats_load(copy, app->lvl);
    stats_save(copy, &stats);
    return (1);
}

static void leave_editor(t_app *app)
{
    app->confirm = 0;
    app->screen = app->quit_after ? QUIT : MENU;
}

static void confirm_box(t_app *app)
{
    const char *text = "Unsaved level!";

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.7f));
    text_draw(text, (SCREEN_X - text_width(text, 40)) / 2, 200, 40, ORANGE);
    if (gd_button((Rectangle){390, 290, 500, 60}, "Save and leave", 28, 0))
    {
        if (save_level(app))
            leave_editor(app);
        else
            app->confirm = 0;
    }
    else if (gd_button((Rectangle){390, 370, 500, 60}, "Leave without saving", 28, 0))
        leave_editor(app);
    else if (gd_button((Rectangle){390, 450, 500, 60}, "Cancel", 28, 0)
        || IsKeyPressed(KEY_ESCAPE))
        app->confirm = 0;
}

// 1 au clic gauche, -1 au clic droit, 0 sinon
static int choice(Rectangle r, const char *label)
{
    int over = CheckCollisionPointRec(GetMousePosition(), r);

    gd_button(r, label, 22, 0);
    if (!over)
        return (0);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return (1);
    return (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ? -1 : 0);
}

// bouton des reglages et choix de la musique
static void level_options(t_app *app)
{
    if (gd_button((Rectangle){8, 10, 90, 50}, "Level", 22, 0))
    {
        app->level_menu = 1;
        app->preview = 0;
        app->painting = 0;
        app->selecting = 0;
    }
    DrawRectangle(8, 62, 90, 8, app->lvl->bg);
    int step = choice((Rectangle){104, 10, 196, 50}, app->lvl->music[0]
        ? GetFileNameWithoutExt(app->lvl->music) : "No music");

    if (step)
    {
        invalidate(app->lvl);
        music_next(app->lvl->music, step);
        app->preview = 0;
    }
}

// lance ou coupe l'ecoute, a partir du milieu de la vue
static void toggle_preview(t_app *app)
{
    app->preview = !app->preview;
    if (!app->preview)
        return (music_stop());
    // tout a gauche : depuis le debut du niveau
    double time = app->scroll <= 0 ? 0 : time_at_x(app->lvl,
            screen_pos_y(100), app->scroll + SCREEN_X / 2 / app->edit_zoom
            - screen_pos_y(100) / 2);
    double at = app->lvl->music_offset + time;

    music_start(app->lvl->music);
    music_once();
    if (music_time() < 0 || at >= music_length())
    {
        app->preview = 0;
        music_stop();
        celebrate(app->lvl->music[0] ? "SONG IS OVER HERE" : "NO MUSIC");
        return ;
    }
    music_seek(at);
}

// temps du niveau pendant l'ecoute
static double preview_time(t_app *app)
{
    return (fmax(0, music_time() - app->lvl->music_offset));
}

// barre a l'endroit du niveau ou en est la musique, la vue la suit
static void playhead(t_app *app)
{
    double time = preview_time(app);
    double size = screen_pos_y(100);

    if (!app->preview)
        return ;
    if (music_time() < 0)    // fin du morceau
    {
        app->preview = 0;
        return ;
    }
    double x = x_at_time(app->lvl, size, time) + size / 2;

    app->scroll = fmax(0, x - SCREEN_X / 2 / app->edit_zoom);
    float sx = (x - app->scroll) * app->edit_zoom;

    DrawRectangle(sx - 4, 70, 9, GROUND_Y - 70, BLACK);
    DrawRectangle(sx - 2, 70, 5, GROUND_Y - 70, YELLOW_UI);
    text_draw(TextFormat("%d:%02d", (int)time / 60, (int)time % 60),
        sx + 12, 80, 26, YELLOW_UI);
}

// Scale around the bottom left so objects on the floor stay grounded.
static void scale_selection(t_lvl *lvl, int delta)
{
    invalidate(lvl);
    double b = screen_pos_x(100);
    for (size_t i=0; i<lvl->nb_obj; ++i)
    {
        t_obj *o = lvl->objs[i];
        if (!o->selected) continue;
        int q = lround(4*o->w/b) + delta;
        if (q < 1 || q > 8) continue;
        o->y += o->w - b*q/4;
        o->w = o->h = b*q/4;
    }
}

static double move_step(t_app *a)
{
    static const double values[]={1,.25,.1,.025};
    return values[a->precision];
}

static void toolbar(t_app *a)
{
    t_lvl *l=a->lvl;
    DrawRectangle(0,TOOLBAR_Y,SCREEN_X,SCREEN_Y-TOOLBAR_Y,YELLOW_UI);
    DrawRectangle(0,TOOLBAR_Y,SCREEN_X,54,DARK_BG);
    if(gd_button((Rectangle){16,540,146,40},"Build",23,!a->editing)){
        clear_selection(l);
        a->editing=a->selecting=a->dragging=a->painting=0;
    }
    if(gd_button((Rectangle){171,540,146,40},"Edit",23,a->editing)){
        a->editing=1;
        a->painting=0;
    }
    int n=count_selected(l);
    text_draw(TextFormat("%d selected    /    %d objects",n,(int)l->nb_obj),343,548,20,WHITE);
    int step=IsKeyDown(KEY_LEFT_SHIFT)?10:1,filter=l->filter;
    if(gd_button((Rectangle){712,540,48,40},"-",22,0))filter-=step;
    if(gd_button((Rectangle){764,540,157,40},filter?TextFormat("Layer %d",filter-1):"Layer: All",19,0))filter=0;
    if(CheckCollisionPointRec(GetMousePosition(),(Rectangle){764,540,157,40}) &&
        IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))a->level_menu=4;
    if(gd_button((Rectangle){925,540,48,40},"+",22,0))filter+=step;
    if(filter!=l->filter){clear_selection(l);n=0;l->filter=fmax(0,fmin(65536,filter));}
    if(a->editing && n && gd_button((Rectangle){984,540,193,40},"Obj settings",20,0))a->level_menu=3;
    if(a->editing && n && gd_button((Rectangle){1185,540,70,40},"",18,0))link_selection(l);
    if(a->editing && n && a->assets.objs[TEX_LOCK].id)
        draw_texture_rect(a->assets.objs[TEX_LOCK],(Rectangle){1206,545,28,30},0,WHITE);
    if(!a->editing){palette(a);return;}
    if(gd_button((Rectangle){16,594,148,46},"Select",20,!a->free_move))a->free_move=0;
    if(gd_button((Rectangle){171,594,148,46},"Free move",20,a->free_move))a->free_move=1;
    if(gd_button((Rectangle){16,650,148,46},"Select all",20,0))select_all(l);
    if(gd_button((Rectangle){171,650,148,46},"Clear",20,0))clear_selection(l);
    if(gd_button((Rectangle){336,594,162,46},TextFormat("Step  %g",move_step(a)),20,0))
        a->precision=(a->precision+1)%4;
    if(gd_button((Rectangle){336,650,162,46},"Rotate 90",20,0) && n)rotate_selection(l,1);
    const char *names[]={"Left","Right","Up","Down"};
    int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    for(int k=0;k<4;k++)
        if(gd_button((Rectangle){514+k%2*104,594+k/2*56,98,46},names[k],20,0))
            move_selection(l,move_step(a)*dx[k],move_step(a)*dy[k]);
    if(n){
        int q=0;
        for(size_t i=0;i<l->nb_obj;i++)if(l->objs[i]->selected){
            q=lround(l->objs[i]->w*100/screen_pos_x(100));break;
        }
        text_draw(TextFormat("%.2fx",q*.01),802,586,17,BLACK);
        DrawRectangle(738,618,198,6,DARK_BG);
        DrawRectangle(734+(q-25)*198/175,609,9,24,BLACK);
        static int sliding;
        Vector2 m=GetMousePosition();
        if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT))sliding=0;
        if(CheckCollisionPointRec(m,(Rectangle){731,600,212,42}) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))sliding=1;
        if(sliding){
            int size=fmax(25,fmin(200,lround(25+(m.x-738)*175/198)));
            invalidate(l);
            for(size_t i=0;i<l->nb_obj;i++){
                t_obj *o=l->objs[i];
                if(!o->selected)continue;
                double w=screen_pos_x(size);
                o->y+=o->w-w;o->w=o->h=w;
            }
        }
        if(gd_button((Rectangle){736,650,204,46},"Color",20,0)){
            a->level_menu=2;a->painting=a->preview=0;
        }
    }
    if(gd_button((Rectangle){1110,650,148,46},"Delete",20,0))delete_selection(l);
}

static void begin_drag(t_app *a)
{
    Vector2 m=mouse_world(a);
    Rectangle point={m.x,m.y,.01f,.01f};
    t_lvl view=nearby(a->lvl,m.x,m.x,1);
    for(size_t i=view.nb_obj;i-->0;){
        t_obj *o=view.objs[i];
        if(!editable(a->lvl,o)||!object_hit(o,point))continue;
        if(!o->selected){clear_selection(a->lvl);o->selected=1;select_links(a->lvl);}
        a->dragging=1;
        a->drag_anchor=m;
        return;
    }
    clear_selection(a->lvl);
}

static void drag_selection(t_app *a)
{
    if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        a->dragging=0;
        if(!IsMouseButtonReleased(MOUSE_BUTTON_LEFT))return;
    }
    if(!mouse_on_grid())return;
    Vector2 m=mouse_world(a);
    double unit=screen_pos_x(100)/40;
    double x=round((m.x-a->drag_anchor.x)/unit);
    double y=round((m.y-a->drag_anchor.y)/unit);
    if(x || y){
        // Clamp each axis independently so dragging along the floor works.
        for(size_t i=0;i<a->lvl->nb_obj;i++){
            t_obj *o=a->lvl->objs[i];
            if(!o->selected)continue;
            x=fmax(x,ceil(-o->x/unit-.0001));
            y=fmin(y,floor((GROUND_Y-o->y-o->h)/unit+.0001));
        }
        move_selection(a->lvl,x/40,y/40);
        a->drag_anchor.x+=x*unit;
        a->drag_anchor.y+=y*unit;
    }
}

void editor_screen(t_app *app)
{
    int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int selected = count_selected(app->lvl);

    // fenetre ouverte : le niveau est affiche mais plus modifiable
    if (app->confirm)
    {
        DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
        draw_level(app);
        app->painting = 0;
        app->selecting = 0;
        confirm_box(app);
        return ;
    }
    if (app->level_menu)
    {
        DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
        draw_level(app);
        if(app->level_menu>=3)object_panel(app);
        else {level_menu(app);app->lvl->dirty=1;}
        if(!app->level_menu)history_update(app);
        return ;
    }
    static int help;

    if (IsKeyPressed(KEY_F1) || (help && IsKeyPressed(KEY_ESCAPE)))
    {
        help = !help;
        app->painting = 0;
        app->selecting = 0;
    }
    if (help)
    {
        draw_help();
        return ;
    }
    move_view(app);
    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, app->lvl->bg);
    if (action_pressed(ACT_HITBOX))
        app->hitboxes = !app->hitboxes;
    // calcule la vue avant de dessiner le niveau
    if (app->preview && music_time() >= 0)
        app->scroll = fmax(0, x_at_time(app->lvl, screen_pos_y(100),
                preview_time(app)) - SCREEN_X / 2 / app->edit_zoom);
    draw_level(app);
    playhead(app);
    if (gd_button(LISTEN_BTN, app->preview ? "Stop" : "Listen", 26,
            app->preview) || IsKeyPressed(KEY_P))
        toggle_preview(app);
    toolbar(app);
    if(app->level_menu)return;
    selected=count_selected(app->lvl);
    DrawRectangle(0, 0, SCREEN_X, 70, Fade(BLACK, 0.6f));
    level_options(app);
    if (app->level_menu)
        return ;
    // R : tourne la selection, ou a defaut l'objet a poser
    if (action_pressed(ACT_ROTATE))
    {
        int turn = shift ? 3 : 1;

        if (selected>1)
            rotate_selection(app->lvl,turn);
        else if(selected){
            invalidate(app->lvl);
            for(size_t i=0;i<app->lvl->nb_obj;i++)
                if(app->lvl->objs[i]->selected)
                    app->lvl->objs[i]->rot=obj_rotate(app->lvl->objs[i]->rot,turn);
        }
        else
            app->rot = obj_rotate(app->rot, turn);
    }
    int mirror = 0;
    if (IsKeyPressed(KEY_F) || gd_button((Rectangle){app->editing?956:790, app->editing?594:642, 142, 44},
            "Flip X (F)", 20, !selected && (app->rot & OBJ_FLIP_X)))
        mirror ^= OBJ_FLIP_X;
    if (IsKeyPressed(KEY_G) || gd_button((Rectangle){app->editing?1110:940, app->editing?594:642, 142, 44},
            "Flip Y (G)", 20, !selected && (app->rot & OBJ_FLIP_Y)))
        mirror ^= OBJ_FLIP_Y;
    if (mirror)
    {
        if(selected)invalidate(app->lvl);
        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected)
                app->lvl->objs[i]->rot ^= mirror;
        if (!selected)
            app->rot ^= mirror;
    }
    if(selected && IsKeyPressed(KEY_EQUAL))scale_selection(app->lvl,1);
    if(selected && IsKeyPressed(KEY_MINUS))scale_selection(app->lvl,-1);
    if (action_pressed(ACT_DELETE))
        delete_selection(app->lvl);
    int ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (!ctrl)
    {
        // 1 case, ou 0,1 case avec Maj
        double step = shift ? 0.1 : app->editing ? move_step(app) : 1.0;

        move_selection(app->lvl,
            step * (action_repeat(ACT_RIGHT) - action_repeat(ACT_LEFT)),
            step * (action_repeat(ACT_DOWN) - action_repeat(ACT_UP)));
    }
    if (gd_button((Rectangle){308, 10, 110, 50}, "Save", 24, 0)
        || action_pressed(ACT_SAVE) || (ctrl && IsKeyPressed(KEY_S)))
        save_level(app);
    // KEY_W : la touche marquee Z sur un clavier AZERTY
    if (gd_button((Rectangle){424, 10, 110, 50}, "Undo", 24, 0)
        || (ctrl && (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_W))))
        history_step(app, 0);
    if (gd_button((Rectangle){540, 10, 110, 50}, "Redo", 24, 0)
        || (ctrl && IsKeyPressed(KEY_Y)))
        history_step(app, 1);
    // KEY_Q : la touche marquee A sur un clavier AZERTY
    if (ctrl && (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_Q)))
        select_all(app->lvl);
    int copy = gd_button((Rectangle){656, 10, 100, 50}, "Copy", 24, 0);
    int paste = gd_button((Rectangle){762, 10, 100, 50}, "Paste", 24, 0);

    if (copy || (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X))))
        clip_copy(app->lvl);
    if (ctrl && IsKeyPressed(KEY_X))
        delete_selection(app->lvl);
    // souris hors de la grille : on colle au milieu de la vue
    Vector2 at = mouse_on_grid() ? mouse_world(app) : (Vector2){
        app->scroll + SCREEN_X / 2 / app->edit_zoom,
        GROUND_Y - app->scroll_y - screen_pos_y(100)};

    if (paste || (ctrl && IsKeyPressed(KEY_V)))
        clip_paste(app, at);
    if (ctrl && IsKeyPressed(KEY_D) && count_selected(app->lvl))
    {
        // copie decalee d'une case
        clip_copy(app->lvl);
        double b = screen_pos_x(100);
        double left = 1e18;
        double bottom = -1e18;

        for (size_t i = 0; i < app->lvl->nb_obj; i++)
            if (app->lvl->objs[i]->selected)
            {
                t_obj *o = app->lvl->objs[i];

                left = fmin(left, o->x);
                bottom = fmax(bottom, o->y + o->h);
            }
        clip_paste(app, (Vector2){left + b * 1.01, bottom - b * 0.5});
    }
    if (IsKeyPressed(KEY_HOME))
        app->scroll = app->scroll_y = 0;
    int test = gd_button((Rectangle){868, 10, 100, 50}, "Test", 24, 0);

    text_draw(app->name, 982, 10, 22, RAYWHITE);
    int unsaved=app->lvl->dirty || editor_unsaved(app);
    text_draw(unsaved?"unsaved":"saved",982,38,20,unsaved?ORANGE:GREEN);
    draw_celebration(app);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && mouse_on_grid())
    {
        if (app->editing && app->free_move && !shift)
            begin_drag(app);
        else if (shift || app->editing)
        {
            if (!shift) clear_selection(app->lvl);
            app->editing = 1;
            app->selecting = 1;
            app->select_start = mouse_world(app);
            app->painting = 0;
        }
        else if (selected)
        {
            // le premier clic sans Maj ne fait que deselectionner
            clear_selection(app->lvl);
            app->painting = 0;
        }
        else
            app->painting = 1;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && mouse_on_grid() && !app->editing)
        app->painting = 1;
    if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && !IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        app->painting = 0;
    if (app->dragging) drag_selection(app);
    if (app->selecting)
        select_objs(app);
    else if (!app->editing && app->painting && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        paint(app, 0);
    else if (!app->editing && app->painting && IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        paint(app, 1);
    history_update(app);
    if (test || action_pressed(ACT_TEST))
    {
        app->selecting = 0;
        start_play(app, EDITOR);
    }
    else if (IsKeyPressed(KEY_ESCAPE))
    {
        if (selected)
            clear_selection(app->lvl);
        else if (editor_unsaved(app))
        {
            app->confirm = 1;
            app->quit_after = 0;
        }
        else
            app->screen = MENU;
    }
}