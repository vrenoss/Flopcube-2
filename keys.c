#include "app.h"
#include "editor_ui.h"
#include <stdio.h>
#include <string.h>

# define EDIT 1
# define GAME 2
# define ALL (EDIT | GAME)

typedef struct s_bind
{
    const char  *label;
    int         context;    // deux actions du meme contexte : pas la meme touche
    int         def[SLOTS];
} t_bind;

static const t_bind g_binds[ACT_COUNT] = {
    [ACT_UP] = {"Move up", EDIT, {KEY_W}},
    [ACT_DOWN] = {"Move down", EDIT, {KEY_S}},
    [ACT_LEFT] = {"Move left", EDIT, {KEY_A}},
    [ACT_RIGHT] = {"Move right", EDIT, {KEY_D}},
    [ACT_SCROLL_LEFT] = {"Scroll left", EDIT, {KEY_LEFT}},
    [ACT_SCROLL_RIGHT] = {"Scroll right", EDIT, {KEY_RIGHT}},
    [ACT_ROTATE] = {"Rotate", EDIT, {KEY_R}},
    [ACT_DELETE] = {"Delete", EDIT, {KEY_DELETE, KEY_BACKSPACE}},
    [ACT_SAVE] = {"Save", EDIT, {KEY_F5}},
    [ACT_HITBOX] = {"Hitbox", ALL, {KEY_H}},
    [ACT_TEST] = {"Test level", EDIT, {KEY_ENTER}},
    [ACT_RESPAWN] = {"Respawn", GAME, {KEY_R}},
    [ACT_NOCLIP] = {"Noclip", GAME, {KEY_N}},
    [ACT_JUMP] = {"Jump", GAME, {KEY_SPACE}},
    [ACT_FULLSCREEN] = {"Fullscreen", ALL, {KEY_F11}},
    [ACT_CHECKPOINT] = {"Place checkpoint", GAME, {KEY_C}},
    [ACT_UNCHECKPOINT] = {"Remove checkpoint", GAME, {KEY_X}},
};

static int g_keys[ACT_COUNT][SLOTS];
static int g_wait_action = -1;  // case qui attend une touche
static int g_wait_slot;

int action_down(t_action a)
{
    for (int i = 0; i < SLOTS; i++)
        if (g_keys[a][i] && IsKeyDown(g_keys[a][i]))
            return 1;
    return 0;
}

int action_pressed(t_action a)
{
    for (int i = 0; i < SLOTS; i++)
        if (g_keys[a][i] && IsKeyPressed(g_keys[a][i]))
            return 1;
    return 0;
}

int action_repeat(t_action a)
{
    for (int i = 0; i < SLOTS; i++)
        if (g_keys[a][i] && (IsKeyPressed(g_keys[a][i])
                || IsKeyPressedRepeat(g_keys[a][i])))
            return 1;
    return 0;
}

int keys_capturing(void)
{
    return g_wait_action >= 0;
}

static void default_keys(void)
{
    for (int a = 0; a < ACT_COUNT; a++)
        memcpy(g_keys[a], g_binds[a].def, sizeof g_keys[a]);
}

void load_keys(void)
{
    FILE *file = fopen(KEYS_FILE, "r");
    int a, k0, k1, k2;

    default_keys();
    if (!file)
        return ;
    while (fscanf(file, "%d %d %d %d", &a, &k0, &k1, &k2) == 4)
        if (a >= 0 && a < ACT_COUNT)
        {
            g_keys[a][0] = k0;
            g_keys[a][1] = k1;
            g_keys[a][2] = k2;
        }
    fclose(file);
}

static void save_keys(void)
{
    FILE *file = fopen(KEYS_FILE, "w");

    if (!file)
        return ;
    for (int a = 0; a < ACT_COUNT; a++)
        fprintf(file, "%d %d %d %d\n", a,
            g_keys[a][0], g_keys[a][1], g_keys[a][2]);
    fclose(file);
}

// Echap, Maj, Ctrl et 1 a 9 ont deja un role fixe
static int reserved(int key)
{
    return (key == KEY_F10 || key == KEY_ESCAPE || key == KEY_LEFT_SHIFT
        || key == KEY_RIGHT_SHIFT || key == KEY_LEFT_CONTROL
        || key == KEY_RIGHT_CONTROL || (key >= KEY_ONE && key <= KEY_NINE));
}

static void assign(int action, int slot, int key)
{
    for (int a = 0; a < ACT_COUNT; a++)
        for (int i = 0; i < SLOTS; i++)
            if (g_keys[a][i] == key
                && (g_binds[a].context & g_binds[action].context))
                g_keys[a][i] = 0;
    g_keys[action][slot] = key;
    save_keys();
}

static const char *key_name(int key)
{
    if (!key)
        return "-";
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9'))
        return TextFormat("%c", key);
    if (key >= KEY_F1 && key <= KEY_F12)
        return TextFormat("F%d", key - KEY_F1 + 1);
    switch (key)
    {
        case KEY_SPACE: return "Space";
        case KEY_ENTER: return "Enter";
        case KEY_DELETE: return "Del";
        case KEY_BACKSPACE: return "Backspace";
        case KEY_TAB: return "Tab";
        case KEY_UP: return "Up";
        case KEY_DOWN: return "Down";
        case KEY_LEFT: return "Left";
        case KEY_RIGHT: return "Right";
        default: return TextFormat("Key %d", key);
    }
}

static int controls;
static void controls_screen(t_app *app)
{
    Vector2 mouse = GetMousePosition();


    text_draw("CONTROLS", 525, 20, 40, YELLOW_UI);
    text_draw("click: change   right click: clear   "
        "(AZERTY keyboard : W = Z, A = Q)", 320, 68, 18, GRAY);
    for (int a = 0; a < ACT_COUNT; a++)
    {
        int y = 94 + a * 31;

        text_draw(g_binds[a].label, 250, y + 5, 20, RAYWHITE);
        for (int i = 0; i < SLOTS; i++)
        {
            Rectangle r = {520 + i * 180, y, 170, 30};
            int waiting = (g_wait_action == a && g_wait_slot == i);
            int over = CheckCollisionPointRec(mouse, r);

            DrawRectangleRec(r, waiting ? ORANGE : over ? YELLOW_HOVER : YELLOW_UI);
            text_draw(waiting ? "..." : key_name(g_keys[a][i]),
                r.x + 12, r.y + 5, 20, BLACK);
            if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                g_wait_action = a;
                g_wait_slot = i;
                while (GetKeyPressed())
                    ;
            }
            if (over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            {
                g_keys[a][i] = 0;
                save_keys();
            }
        }
    }
    if (g_wait_action >= 0)
    {
        int key = GetKeyPressed();

        if (IsKeyPressed(KEY_ESCAPE))
            g_wait_action = -1;
        else if (key && !reserved(key))
        {
            assign(g_wait_action, g_wait_slot, key);
            g_wait_action = -1;
        }
        return ;
    }

    if (button(app, BTN_LEVEL, (Rectangle){920, 640, 300, 60}, "DEFAULTS"))
    {
        default_keys();
        save_keys();
    }
    if (button(app, BTN_BACK, (Rectangle){40, 640, 200, 60}, "BACK")
        || IsKeyPressed(KEY_ESCAPE))
        controls = 0;
}


#define PREF_FILE "options.cfg"
static const int limits[]={30,60,75,90,120,144,165,180,200,240,280,300,360,480,540,720,0};
#define LIMIT_COUNT ((int)(sizeof limits / sizeof limits[0]))
static int limit=720, sync_on=1, volume=100, counter=1;
static int dragging, save_error;
int replace_file(const char *from,const char *to);

int show_fps(void){return counter;}

static void save_preferences(void)
{
    FILE *f=fopen(PREF_FILE ".tmp","w");
    save_error=1;
    if(!f)return;
    int ok=fprintf(f,"%d %d %d %d\n",limit,sync_on,volume,counter)>0;
    if(fclose(f)==0 && ok && replace_file(PREF_FILE ".tmp",PREF_FILE)==0)
        save_error=0;
}

static void apply_display(void)
{
    if(sync_on)SetWindowState(FLAG_VSYNC_HINT);
    else ClearWindowState(FLAG_VSYNC_HINT);
    SetTargetFPS(sync_on?0:limit);
}

static void read_preferences(void)
{
    int fps,sync,vol,show;
    FILE *f=fopen(PREF_FILE,"r");
    if(!f)return;
    int n=fscanf(f,"%d %d %d %d",&fps,&sync,&vol,&show);
    fclose(f);
    if(n!=4 || (unsigned)sync>1 || (unsigned)show>1 || (unsigned)vol>100)return;
    for(int i=0;i<LIMIT_COUNT;i++)
        if(limits[i]==fps){
            limit=fps;sync_on=sync;volume=vol;counter=show;
            break;
        }
}

void load_preferences(void)
{
    read_preferences();
    apply_display();
    if(IsAudioDeviceReady())SetMasterVolume(volume/100.f);
}

void toggle_vsync(void)
{
    sync_on=!sync_on;
    apply_display();
    save_preferences();
}

static void change_limit(int direction)
{
    int i=0;
    while(i<LIMIT_COUNT && limits[i]!=limit)i++;
    limit=limits[(i+direction+LIMIT_COUNT)%LIMIT_COUNT];
    sync_on=0;
    apply_display();
    save_preferences();
}

static void volume_control(void)
{
    Vector2 m=GetMousePosition();
    Rectangle track={520,364,458,54};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m,track))
        dragging=1;
    int step=gd_button((Rectangle){985,363,56,56},"+",30,0)
        -gd_button((Rectangle){457,363,56,56},"-",30,0);
    if(dragging || step){
        int next=dragging?(int)((m.x-535)*100/428+.5f):volume+step;
        volume=next<0?0:next>100?100:next;
        if(IsAudioDeviceReady())SetMasterVolume(volume/100.f);
        if(step || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
            dragging=0;
            save_preferences();
        }
    }
    text_draw(TextFormat("Volume   %d%%",volume),235,374,29,WHITE);
    DrawRectangle(530,378,438,26,BLACK);
    DrawRectangle(535,383,428,16,GRAY);
    int w=428*volume/100;
    DrawRectangle(535,383,w,16,YELLOW_UI);
    DrawRectangle(525+w,369,20,44,BLACK);
    DrawRectangle(529+w,373,12,36,YELLOW_UI);
}

void keys_screen(t_app *app)
{
    if(controls){controls_screen(app);return;}
    text_draw("OPTIONS",(SCREEN_X-text_width("OPTIONS",60))/2,45,60,YELLOW_UI);
    text_draw("FPS limit",235,162,29,WHITE);
    if(gd_button((Rectangle){457,150,56,56},"-",30,0))change_limit(-1);
    if(gd_button((Rectangle){985,150,56,56},"+",30,0))change_limit(1);
    const char *label=sync_on?"VSync":limit?TextFormat("%d FPS",limit):"Unlimited";
    text_draw(label,749-text_width(label,34)/2,158,34,YELLOW_UI);
    if(gd_button((Rectangle){235,241,386,62},sync_on?"VSync ON (F10)":"VSync OFF (F10)",28,sync_on))
        toggle_vsync();
    if(gd_button((Rectangle){654,241,387,62},counter?"FPS counter ON":"FPS counter OFF",28,counter)){
        counter=!counter;save_preferences();
    }
    volume_control();
    if(gd_button((Rectangle){490,487,300,70},"Controls",37,0))controls=1;
    if(save_error)text_draw("Could not save options.cfg",450,580,22,ORANGE);
    resolution_button(app);
    if(gd_button((Rectangle){920,640,300,60},"Defaults",29,0)){
        volume=100;limit=720;counter=sync_on=1;
        apply_display();
        if(IsAudioDeviceReady())SetMasterVolume(1);
        save_preferences();
    }
    if(button(app,BTN_BACK,(Rectangle){40,640,200,60},"BACK") || IsKeyPressed(KEY_ESCAPE)){
        if(dragging){dragging=0;save_preferences();}
        controls=0;
        app->screen=MENU;
    }
}
