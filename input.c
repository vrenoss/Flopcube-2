#include "player.h"
#include "raylib.h"
#include "keys.h"

// a appeler avant les collisions : retient le clic pour les orbs
void read_jump(t_player *player)
{
    int down = action_down(ACT_JUMP);

    if (down && !player->held)
        player->buffer = 1;
    if (!down)
        player->buffer = 0;
    player->held = down;
}

void check_player_input(t_player *player)
{
    if (action_down(ACT_JUMP))
        player_jump(player);
}