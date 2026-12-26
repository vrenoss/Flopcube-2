#include "raylib.h"
#include "player.h"
#include "screen.h"

int main(void)
{
    
    InitWindow(SCREEN_X, SCREEN_Y, "Window");
    SetTargetFPS(60);
    t_player *player = create_player(screen_pos_x(50), screen_pos_y(800), screen_pos_x(100));

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        update_physics(player);
        check_player_input(player);
        draw_player(player);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}