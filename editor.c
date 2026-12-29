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
            if (!erase && o->type == app->tool && o->rot == app->rot)
                return ;
            free(o);
            lvl->objs[i] = lvl->objs[--lvl->nb_obj];
            break ;
        }
    }
    if (erase)
        return ;
    add_obj(create_obj(x, y, b, app->tool, app->rot), lvl);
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

// barre du bas : un bouton par objet, avec sa texture et la rotation choisie
static void palette(t_app *app)
{
    for (int i = 0; i < OBJ_COUNT; i++)
    {
        Rectangle slot = {20 + i * 100, GROUND_Y + 20, 90, 90};
        int over = CheckCollisionPointRec(GetMousePosition(), slot);

        if (IsKeyPressed(KEY_ONE + i)
            || (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            app->tool = i;
        DrawRectangleRec(slot, over ? SKYBLUE : RAYWHITE);
        draw_obj(i, app->rot, slot.x + 13, slot.y + 13, 64, &app->assets);
        if ((int)app->tool == i)
            DrawRectangleLinesEx(slot, 5, ORANGE);
    }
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
    if (IsKeyPressed(KEY_H))
        app->hitboxes = !app->hitboxes;
    if (app->hitboxes)
        draw_obj_hitboxes(app->lvl, app->scroll);
    palette(app);
    // R : tourne d'un quart de tour (Maj + R : dans l'autre sens)
    if (IsKeyPressed(KEY_R))
        app->rot = (app->rot + (IsKeyDown(KEY_LEFT_SHIFT) ? 3 : 1)) % 4;
    if (button(app, BTN_SAVE,
            (Rectangle){330, 10, 180, 50}, "SAUVER") || IsKeyPressed(KEY_S))
    {
        MakeDirectory(CUSTOM_DIR);
        app->message = save_lvl(app->lvl, TextFormat(CUSTOM_DIR "/%s.lvl", app->name))
            ? "Sauvegarde OK" : "Echec de la sauvegarde";
    }
    DrawText(TextFormat("%s  %s", app->name, app->message),
        530, 15, 20, BLACK);
    DrawText("clic G/D : poser/effacer  R : tourner  fleches : defiler  "
        "ENTREE : tester  ECHAP : menu", 530, 42, 16, GRAY);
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
