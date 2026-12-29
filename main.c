#include "raylib.h"
#include "player.h"
#include "screen.h"
#include "obj.h"
#include "lvl.h"

#define PHYSICS_DT (1.0 / 60.0)

int main(void)
{
    
    InitWindow(SCREEN_X, SCREEN_Y, "Window");
    SetTargetFPS(720);

    t_assets assets;
    load_assets(&assets);
    t_player *player = create_player(PLAYER_SCREEN_X, screen_pos_x(800), screen_pos_y(100));
    t_lvl *lvl = create_lvl("test");

    add_obj(create_obj(PLAYER_SCREEN_X + player->size,
                    SCREEN_Y - player->size - screen_pos_y(200),
                    player->size, player->size), lvl);
    //add_obj(create_obj(screen_pos_x(150), screen_pos_y(700), screen_pos_x(100), screen_pos_y(100)), lvl);
    //add_obj(create_obj(screen_pos_x(350), screen_pos_y(800), screen_pos_x(100), screen_pos_y(100)), lvl);
    //add_obj(create_obj(screen_pos_x(450), screen_pos_y(900), screen_pos_x(100), screen_pos_y(100)), lvl);
    float size = 1.0f;
    double accumulator = 0.0;
    while (!WindowShouldClose())
    {
        double frame_time = GetFrameTime();
        if (frame_time > 0.25)
            frame_time = 0.25;
        accumulator += frame_time;

        while (accumulator >= PHYSICS_DT)
        {
            //move_forward(player, screen_pos_x(PLAYER_SPEED) * PHYSICS_DT);
            update_physics(player);
            check_player_input(player);
            accumulator -= PHYSICS_DT;
        }
        double alpha = accumulator / PHYSICS_DT;
        double player_x = player->prev_x + (player->x - player->prev_x) * alpha;

        size += GetMouseWheelMove() * 0.1f; // molette pour tester
        if (size < 0.5f)
            size = 0.5f;
        if (size > 2.0f)
            size = 2.0f;

        // le zoom est ancre au sol, a la position du joueur
        Camera2D camera = {0};
        camera.offset = (Vector2){PLAYER_SCREEN_X, SCREEN_Y};
        camera.target = (Vector2){player_x, SCREEN_Y};
        camera.zoom = size;

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode2D(camera);
        draw_objs(lvl, &assets, 0); // la Camera2D gere le defilement
        draw_player(player, &assets, alpha);
        EndMode2D();
        DrawFPS(10, 10);
        EndDrawing();
    }

    unload_assets(&assets);
    CloseWindow();
    return 0;
}