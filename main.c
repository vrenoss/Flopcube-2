#include "raylib.h"
#include "player.h"
#include "screen.h"
#include "obj.h"
#include "lvl.h"

int main(void)
{
    
    InitWindow(SCREEN_X, SCREEN_Y, "Window");
    SetTargetFPS(60);
    t_player *player = create_player(screen_pos_x(50), screen_pos_y(800), screen_pos_x(100));
    t_lvl *lvl = create_lvl("test");

    add_obj(create_obj(screen_pos_x(150), screen_pos_y(400), screen_pos_x(100), screen_pos_y(100)), lvl);
    add_obj(create_obj(screen_pos_x(350), screen_pos_y(500), screen_pos_x(100), screen_pos_y(100)), lvl);\
    add_obj(create_obj(screen_pos_x(450), screen_pos_y(700), screen_pos_x(100), screen_pos_y(100)), lvl);
    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        update_physics(player);
        check_player_input(player);
        draw_player(player);
        draw_objs(lvl);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}