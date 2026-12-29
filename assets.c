#include "assets.h"

void load_assets(t_assets *assets)
{
    assets->player = LoadTexture("assets/player.png");
    assets->block = LoadTexture("assets/block.png");
}

void unload_assets(t_assets *assets)
{
    UnloadTexture(assets->player);
    UnloadTexture(assets->block);
}

void draw_texture_rect(Texture2D tex, Rectangle dst, Color fallback)
{
    if (tex.id == 0)
    {
        DrawRectangleRec(dst, fallback);
        return ;
    }
    Rectangle src = {0, 0, tex.width, tex.height};

    DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
}