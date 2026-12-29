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
        double camera = player->prev_x + (player->x - player->prev_x) * alpha
            - PLAYER_SCREEN_X;

        BeginDrawing();
        ClearBackground(RAYWHITE);
        draw_objs(lvl, &assets, camera);
        draw_player(player, &assets, alpha);
        DrawFPS(10, 10);
        EndDrawing();
    }

    unload_assets(&assets);
    CloseWindow();
    return 0;
}