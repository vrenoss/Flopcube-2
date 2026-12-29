#include "app.h"

int main(void)
{
    InitWindow(SCREEN_X, SCREEN_Y, "Flopcube");
    SetExitKey(KEY_NULL); // ECHAP sert a revenir en arriere
    SetTargetFPS(720);

    t_app app = {.screen = MENU, .message = "", .zoom = 1.0f};

    load_assets(&app.assets);
    app.player = create_player(PLAYER_SCREEN_X,
        GROUND_Y - screen_pos_y(100), screen_pos_y(100));
    while (!WindowShouldClose() && app.screen != QUIT)
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        if (app.screen == MENU)
            menu_screen(&app);
        else if (app.screen == SELECT)
            select_screen(&app);
        else if (app.screen == NAMING)
            naming_screen(&app);
        else if (app.screen == EDITOR)
            editor_screen(&app);
        else
            play_screen(&app);
        EndDrawing();
    }
    free_lvl(app.lvl);
    free(app.player);
    unload_assets(&app.assets);
    CloseWindow();
    return 0;
}
