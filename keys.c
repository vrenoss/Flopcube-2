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
    [ACT_UP] = {"Deplacer en haut", EDIT, {KEY_W}},
    [ACT_DOWN] = {"Deplacer en bas", EDIT, {KEY_S}},
    [ACT_LEFT] = {"Deplacer a gauche", EDIT, {KEY_A}},
    [ACT_RIGHT] = {"Deplacer a droite", EDIT, {KEY_D}},
    [ACT_SCROLL_LEFT] = {"Defiler a gauche", EDIT, {KEY_LEFT}},
    [ACT_SCROLL_RIGHT] = {"Defiler a droite", EDIT, {KEY_RIGHT}},
    [ACT_ROTATE] = {"Tourner", EDIT, {KEY_R}},
    [ACT_DELETE] = {"Effacer", EDIT, {KEY_DELETE, KEY_BACKSPACE}},
    [ACT_SAVE] = {"Sauvegarder", EDIT, {KEY_F5}},
    [ACT_HITBOX] = {"Hitbox", ALL, {KEY_H}},
    [ACT_TEST] = {"Tester le niveau", EDIT, {KEY_ENTER}},
    [ACT_JUMP] = {"Sauter", GAME, {KEY_SPACE}},
    [ACT_FULLSCREEN] = {"Plein ecran", ALL, {KEY_F11}},
    [ACT_CHECKPOINT] = {"Poser un checkpoint", GAME, {KEY_C}},
    [ACT_UNCHECKPOINT] = {"Retirer un checkpoint", GAME, {KEY_X}},
    [ACT_PREVIEW] = {"Ecouter la musique", EDIT, {KEY_P}},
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
    return (key == KEY_ESCAPE || key == KEY_LEFT_SHIFT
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
        case KEY_SPACE: return "Espace";
        case KEY_ENTER: return "Entree";
        case KEY_DELETE: return "Suppr";
        case KEY_BACKSPACE: return "Retour";
        case KEY_TAB: return "Tab";
        case KEY_UP: return "Haut";
        case KEY_DOWN: return "Bas";
        case KEY_LEFT: return "Gauche";
        case KEY_RIGHT: return "Droite";
        default: return TextFormat("Touche %d", key);
    }
}

void keys_screen(t_app *app)
{
    Vector2 mouse = GetMousePosition();

    draw_deco(&app->assets);
    text_draw("TOUCHES", 540, 20, 40, YELLOW_UI);
    text_draw("clic : changer   clic droit : vider   "
        "(clavier AZERTY : W = Z, A = Q)", 320, 68, 18, GRAY);
    for (int a = 0; a < ACT_COUNT; a++)
    {
        int y = 100 + a * 33;

        text_draw(g_binds[a].label, 250, y + 5, 20, RAYWHITE);
        for (int i = 0; i < SLOTS; i++)
        {
            Rectangle r = {520 + i * 180, y, 170, 29};
            int waiting = (g_wait_action == a && g_wait_slot == i);
            int over = CheckCollisionPointRec(mouse, r);

            DrawRectangleRec(r, waiting ? ORANGE : over ? YELLOW_HOVER : YELLOW_UI);
            DrawRectangleLinesEx(r, 3, BLACK);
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
    if (button(app, BTN_LEVEL, (Rectangle){920, 640, 300, 60}, "par d\u00e9faut"))
    {
        default_keys();
        save_keys();
    }
    if (button(app, BTN_BACK, (Rectangle){40, 640, 200, 60}, "RETOUR")
        || IsKeyPressed(KEY_ESCAPE))
        app->screen = MENU;
}
