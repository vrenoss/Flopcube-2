#include "community.h"
#include "editor_ui.h"
#include <stdio.h>
#include <string.h>

// le texte n'est ecrit que sur BTN_LEVEL, ou si l'image manque
int button(t_app *app, t_btn id, Rectangle r, const char *label)
{
    Texture2D tex = app->assets.buttons[id];
    int over = CheckCollisionPointRec(GetMousePosition(), r);

    if (tex.id == 0)
        DrawRectangleRec(r, over ? YELLOW_HOVER : YELLOW_UI);
    else
        DrawTexturePro(tex, (Rectangle){0, 0, tex.width, tex.height}, r,
            (Vector2){0, 0}, 0.0f, over ? LIGHTGRAY : WHITE);
    if (tex.id == 0 || id == BTN_LEVEL)
        text_draw(label, r.x + (r.width - text_width(label, 30)) / 2,
            r.y + (r.height - 30) / 2, 30, BLACK);
    return (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
}

static void title(const char *text)
{
    text_draw(text, (SCREEN_X - text_width(text, 60)) / 2, 70, 60, YELLOW_UI);
}

void resolution_button(t_app *app)
{
    static const int sizes[][2] = {
        {960, 540}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}
    };
    int count = sizeof sizes / sizeof sizes[0];
    int full = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    const char *label = full ? "Fullscreen"
        : TextFormat("Screen: %dx%d", GetScreenWidth(), GetScreenHeight());

    if (!gd_button((Rectangle){490, 640, 300, 60}, label, 28, 0))
        return ;
    if (full)
    {
        // apres le plein ecran, on repart de la plus petite taille
        ToggleBorderlessWindowed();
        app->res = 0;
    }
    else if (++app->res >= count)
    {
        ToggleBorderlessWindowed();
        return ;
    }
    SetWindowSize(sizes[app->res][0], sizes[app->res][1]);

    int m = GetCurrentMonitor();
    Vector2 pos = GetMonitorPosition(m);

    SetWindowPosition(
        pos.x + (GetMonitorWidth(m) - sizes[app->res][0]) / 2,
        pos.y + (GetMonitorHeight(m) - sizes[app->res][1]) / 2);
}

void menu_screen(t_app *app)
{
    text_draw("FLOPCUBE", (SCREEN_X - text_width("FLOPCUBE", 60)) / 2,
        70, 60, YELLOW_UI);
    draw_dancing_two((SCREEN_X + text_width("FLOPCUBE", 60)) / 2 + 30, 105);
    draw_splash((SCREEN_X + text_width("FLOPCUBE", 60)) / 2 + 60, 175);
    if (button(app, BTN_PLAY,
            (Rectangle){490, 220, 300, 70}, "PLAY"))
    {
        app->scroll = 0;
        app->message = "";
        app->screen = SELECT;
    }
    if (button(app, BTN_EDITOR,
            (Rectangle){490, 320, 300, 70}, "EDITOR"))
    {
        app->name[0] = '\0';
        app->scroll = 0;
        app->message = "";
        app->screen = NAMING;
    }
    if (gd_button((Rectangle){490, 610, 300, 66}, "Community", 36, 0))
        community_open(app);
    if (button(app, BTN_QUIT,
        (Rectangle){490, 520, 300, 70}, "QUIT"))
        app->screen = QUIT;
    if (gd_button((Rectangle){490, 420, 300, 70}, "options", 44, 0))
        app->screen = KEYS_MENU;
}

// affiche les niveaux d'un dossier, renvoie 1 et remplit path si on clique
static int level_list(t_app *app, const char *dir, int top, int rows,
    char *path, size_t size)
{
    FilePathList files = {0};
    int clicked = 0;

    if (DirectoryExists(dir))
        files = LoadDirectoryFilesEx(dir, ".lvl", false);
    app->scroll -= GetMouseWheelMove();
    if (app->scroll > (int)files.count - rows)
        app->scroll = (int)files.count - rows;
    if (app->scroll < 0)
        app->scroll = 0;
    for (int i = 0; i < rows && i + (int)app->scroll < (int)files.count; i++)
    {
        const char *file = files.paths[i + (int)app->scroll];

        if (button(app, BTN_LEVEL, (Rectangle){390, top + i * 72, 500, 60},
                GetFileNameWithoutExt(file)))
        {
            snprintf(path, size, "%s", file);
            clicked = 1;
        }
        t_stats s = stats_read(file);

        text_draw(TextFormat("%d attempts", s.attempts), 908, top + i * 72 + 6,
            20, RAYWHITE);
        text_draw(TextFormat("best %d%%", s.best), 908, top + i * 72 + 32,
            20, YELLOW_UI);
    }
    if (files.count == 0)
        text_draw("No levels", 550, top + 20, 30, GRAY);
    UnloadDirectoryFiles(files);
    return (clicked);
}

void select_screen(t_app *app)
{
    char path[512];

    title("LEVELS");
    if (button(app, BTN_OFFICIAL, (Rectangle){320, 150, 300, 60}, "Main Levels"))
    {
        app->custom = 0;
        app->scroll = 0;
    }
    if (button(app, BTN_CUSTOM, (Rectangle){660, 150, 300, 60}, "Your Levels"))
    {
        app->custom = 1;
        app->scroll = 0;
    }
    // trait sous l'onglet actif
    DrawRectangle(app->custom ? 660 : 320, 216, 300, 5, ORANGE);
    if (level_list(app, app->custom ? CUSTOM_DIR : OFFICIAL_DIR, 240, 5,
            path, sizeof path))
    {
        free_lvl(app->lvl);
        app->lvl = load_lvl(path);
        TextCopy(app->lvl_path, path);
        if (app->lvl)
            open_card(app, SELECT, 0);
        else
            app->message = "Invalid level file";
    }
    text_draw(app->message, 390, 605, 25, RED);
    if (button(app, BTN_BACK, (Rectangle){40, 630, 200, 60}, "BACK")
        || IsKeyPressed(KEY_ESCAPE))
        app->screen = MENU;
}

// ouvre le niveau s'il existe, sinon en cree un vide
static void open_editor(t_app *app)
{
    const char *path = TextFormat(CUSTOM_DIR "/%s.lvl", app->name);

    free_lvl(app->lvl);
    app->lvl = FileExists(path) ? load_lvl(path) : create_lvl("lvl");
    if (!app->lvl)
    {
        app->message = "Invalid level file";
        return ;
    }
    app->scroll = 0;
    app->editing=app->dragging=app->free_move=app->precision=0;
    app->tool = OBJ_BLOCK1;
    app->rot = 0;
    app->painting = 0;
    app->edit_zoom = 1.0f;
    app->selecting = 0;
    app->message = "";
    app->screen = EDITOR;
    app->scroll_y = 0;
    app->saved_hash = lvl_hash(app->lvl);
    app->confirm = 0;
    app->level_menu = 0;
    history_reset(app);
}

void naming_screen(t_app *app)
{
    size_t len = strlen(app->name);
    int c;

    while ((c = GetCharPressed()) > 0)
    {
        int valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
            || (c >= '0' && c <= '9') || c == '_' || c == '-';

        if (valid && len < sizeof app->name - 1)
        {
            app->name[len++] = c;
            app->name[len] = '\0';
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && len > 0)
        app->name[--len] = '\0';
    title("Your levels");
    DrawRectangleRounded((Rectangle){260, 150, 760, 480}, 0.04f, 8,
        Fade(BLACK, 0.35f));
    Rectangle box = {390, 170, 500, 60};
    int exists = len > 0
        && FileExists(TextFormat(CUSTOM_DIR "/%s.lvl", app->name));

    DrawRectangleRec(box, RAYWHITE);
    DrawRectangleLinesEx(box, 4, YELLOW_UI);
    text_draw(len ? app->name : "Level name...", 410, 184, 30,
        len ? BLACK : GRAY);
    if ((int)(GetTime() * 2) % 2)    // curseur clignotant
        DrawRectangle(len ? 412 + text_width(app->name, 30) : 406, 182,
            3, 36, BLACK);
    if ((button(app, BTN_LEVEL, (Rectangle){490, 245, 300, 60},
                exists ? "Open" : "Create")
            || IsKeyPressed(KEY_ENTER)) && len > 0)
        open_editor(app);
    char path[512];

    text_draw("Or continue a level:", 390, 312, 22, RAYWHITE);
    if (app->screen == NAMING
        && level_list(app, CUSTOM_DIR, 345, 4, path, sizeof path))
    {
        snprintf(app->name, sizeof app->name, "%s",
            GetFileNameWithoutExt(path));
        open_editor(app);
    }
    text_draw(app->message, 390, 640, 25, RED);
    if (button(app, BTN_BACK, (Rectangle){40, 640, 200, 60}, "BACK")
        || IsKeyPressed(KEY_ESCAPE))
        app->screen = MENU;
}
