#include "player.h"
#include "raylib.h"

void check_player_input(t_player *player)
{
    if (IsKeyDown(KEY_SPACE))
        player_jump(player);
}