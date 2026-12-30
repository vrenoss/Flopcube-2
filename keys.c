#include "app.h"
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

void keys_screen(t_app *app)
{
    Vector2 mouse = GetMousePosition();

    text_draw(IsWindowState(FLAG_VSYNC_HINT)?"F10: VSync ON":"F10: 720 FPS",25,25,20,YELLOW_UI);
    text_draw("OPTIONS", 540, 20, 40, YELLOW_UI);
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
    resolution_button(app);
    if (button(app, BTN_LEVEL, (Rectangle){920, 640, 300, 60}, "DEFAULTS"))
    {
        default_keys();
        save_keys();
    }
    if (button(app, BTN_BACK, (Rectangle){40, 640, 200, 60}, "BACK")
        || IsKeyPressed(KEY_ESCAPE))
        app->screen = MENU;
}
