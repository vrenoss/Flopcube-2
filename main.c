#include "community.h"
#include "app.h"

static void draw_screen(t_app *app)
{
    if (app->screen == CARD) level_card(app);
    else if (app->screen == COMMUNITY)
        community_screen(app);
    else if (app->screen == MENU)
        menu_screen(app);
    else if (app->screen == SELECT)
        select_screen(app);
    else if (app->screen == NAMING)
        naming_screen(app);
    else if (app->screen == KEYS_MENU)
        keys_screen(app);
    else if (app->screen == EDITOR)
        editor_screen(app);
    else
        play_screen(app);
}

int main(void)
{
#ifdef _WIN32
    extern void use_executable_folder(void);
    use_executable_folder();
#endif
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SCREEN_X, SCREEN_Y, "Flopcube");
    load_font();
    InitAudioDevice();
    SetExitKey(KEY_NULL); // ECHAP sert a revenir en arriere
    int vsync = 1;
    SetTargetFPS(0);

    static t_app app = {.screen = MENU, .message = ""};
    // le jeu est dessine en 1280x720, puis agrandi a la taille de la fenetre
    RenderTexture2D canvas = LoadRenderTexture(SCREEN_X, SCREEN_Y);

    SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);
    load_keys();
    load_assets(&app.assets);
    app.player = create_player(PLAYER_SCREEN_X,
        GROUND_Y - screen_pos_y(100), screen_pos_y(100));
    while (app.screen != QUIT)
    {
        // croix de la fenetre : on previent si le niveau n'est pas sauvegarde
        if (WindowShouldClose())
        {
            int editing = app.screen == EDITOR
                || (app.screen == PLAY && app.back == EDITOR);

            if (!editing || !editor_unsaved(&app))
                break ;
            app.screen = EDITOR;
            app.confirm = 1;
            app.quit_after = 1;
        }
        if (!keys_capturing() && action_pressed(ACT_FULLSCREEN))
            ToggleBorderlessWindowed();

        if (!keys_capturing() && IsKeyPressed(KEY_F10))
        {
            vsync = !vsync;
            if (vsync) SetWindowState(FLAG_VSYNC_HINT);
            else ClearWindowState(FLAG_VSYNC_HINT);
            SetTargetFPS(vsync ? 0 : 720);
        }
        // meme echelle en x et en y pour ne pas deformer l'image
        float sx = (float)GetScreenWidth() / SCREEN_X;
        float sy = (float)GetScreenHeight() / SCREEN_Y;
        float scale = sx < sy ? sx : sy;
        Rectangle dst = {(GetScreenWidth() - SCREEN_X * scale) / 2,
            (GetScreenHeight() - SCREEN_Y * scale) / 2,
            SCREEN_X * scale, SCREEN_Y * scale};

        // la souris reste en coordonnees 1280x720
        SetMouseOffset(-dst.x, -dst.y);
        SetMouseScale(1 / scale, 1 / scale);
        BeginTextureMode(canvas);
        ClearBackground(DARK_BG);

        draw_screen(&app);
        score_poll(&app);
        // la musique ne joue que pendant la partie
        if (app.screen != EDITOR || app.confirm)
            app.preview = 0;
        if (app.screen != PLAY && !app.preview)
            music_stop();
        music_update();
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        // hauteur negative : une RenderTexture est stockee a l'envers
        DrawTexturePro(canvas.texture,
            (Rectangle){0, 0, SCREEN_X, -SCREEN_Y}, dst,
            (Vector2){0, 0}, 0.0f, WHITE);
        EndDrawing();
    }
    community_close();
    clear_checkpoints(&app);
    free_lvl(app.lvl);
    free(app.player);
    unload_assets(&app.assets);
    UnloadRenderTexture(canvas);
    unload_font();
    music_stop();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
