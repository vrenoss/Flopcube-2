#include "player.h"
#include "raylib.h"
#include "keys.h"

void check_player_input(t_player *player)
{
    if (action_down(ACT_JUMP))
        player_jump(player);
}