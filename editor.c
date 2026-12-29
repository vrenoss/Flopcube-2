#include "app.h"
#include <math.h>

// pose ou efface un objet dans la case sous la souris
static void paint(t_app *app, int erase)
{
    Vector2 mouse = GetMousePosition();
    double b = screen_pos_x(100);
    int col = floor((mouse.x + app->scroll) / b);
    int row = floor((GROUND_Y - mouse.y) / b);
    double x = col * b;
    double y = GROUND_Y - (row + 1) * b;
    t_lvl *lvl = app->lvl;

    if (col < 0 || col > 65535 || row < 0 || mouse.y < 70)
        return ;
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        if (fabs(o->x - x) < 1 && fabs(o->y - y) < 1)
        {
            if (!erase && o->type == app->tool)
                return ;
            free(o);
            lvl->objs[i] = lvl->objs[--lvl->nb_obj];
            break ;
        }
    }
    if (erase)
        return ;
    if (app->tool == OBJ_SPIKE)
        add_obj(create_spike(x, y, b), lvl);
    else
        add_obj(create_obj(x, y, b, b), lvl);
}

static void draw_grid(t_app *app)
{
    double b = screen_pos_x(100);

    for (double x = -fmod(app->scroll, b); x < SCREEN_X; x += b)
        DrawLine(x, 0, x, GROUND_Y, LIGHTGRAY);
    for (double y = GROUND_Y; y > 0; y -= b)
        DrawLine(0, y, SCREEN_X, y, LIGHTGRAY);
    DrawRectangle(0, GROUND_Y, SCREEN_X, SCREEN_Y - GROUND_Y, DARKBLUE);
    // depart du joueur
    DrawRectangleLines(PLAYER_SCREEN_X - app->scroll, GROUND_Y - b, b, b, RED);
}

void editor_screen(t_app *app)
{
    if (IsKeyDown(KEY_RIGHT))
        app->scroll += 800 * GetFrameTime();
    if (IsKeyDown(KEY_LEFT))
        app->scroll -= 800 * GetFrameTime();
    app->scroll -= GetMouseWheelMove() * screen_pos_x(100);
    if (app->scroll < 0)
        app->scroll = 0;
    draw_grid(app);
    draw_objs(app->lvl, &app->assets, app->scroll);
    if (button(app, BTN_BLOCK,
            (Rectangle){10, 10, 150, 50}, "BLOC") || IsKeyPressed(KEY_ONE))
        app->tool = OBJ_BLOCK;
    if (button(app, BTN_SPIKE,
            (Rectangle){170, 10, 150, 50}, "PIQUE") || IsKeyPressed(KEY_TWO))
        app->tool = OBJ_SPIKE;
    if (button(app, BTN_SAVE,
            (Rectangle){330, 10, 180, 50}, "SAUVER") || IsKeyPressed(KEY_S))
    {
        MakeDirectory(CUSTOM_DIR);
        app->message = save_lvl(app->lvl, TextFormat(CUSTOM_DIR "/%s.lvl", app->name))
            ? "Sauvegarde OK" : "Echec de la sauvegarde";
    }
    DrawText(TextFormat("%s - outil : %s  %s", app->name,
            app->tool == OBJ_BLOCK ? "bloc" : "pique", app->message),
        530, 15, 20, BLACK);
    DrawText("clic G/D : poser/effacer  fleches : defiler  "
        "ENTREE : tester  ECHAP : menu", 530, 42, 18, GRAY);
    // on ne peint qu'apres un nouveau clic fait dans l'editeur
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
        || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        app->painting = 1;
    if (app->painting && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        paint(app, 0);
    else if (app->painting && IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
        paint(app, 1);
    if (IsKeyPressed(KEY_ENTER))
        start_play(app, EDITOR);
    else if (IsKeyPressed(KEY_ESCAPE))
        app->screen = MENU;
}
