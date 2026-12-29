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

void draw_texture_rect(Texture2D tex, Rectangle dst, float angle, Color fallback)
{
    Vector2 center = {dst.width / 2, dst.height / 2};

    dst.x += center.x;
    dst.y += center.y;
    if (tex.id == 0)
    {
        DrawRectanglePro(dst, center, angle, fallback);
        return ;
    }
    Rectangle src = {0, 0, tex.width, tex.height};

    DrawTexturePro(tex, src, dst, center, angle, WHITE);
}