#include "assets.h"

// meme ordre que t_btn
static const char *g_buttons[BTN_COUNT] = {
    "play", "editor", "quit", "back", "open",
    "block", "spike", "save", "level",
    "official", "custom"
};

void load_assets(t_assets *assets)
{
    assets->player = LoadTexture("assets/player.png");
    assets->block = LoadTexture("assets/block.png");
    assets->spike = LoadTexture("assets/spike.png");
    for (int i = 0; i < BTN_COUNT; i++)
        assets->buttons[i] = LoadTexture(
            TextFormat("assets/ui/%s.png", g_buttons[i]));
}

void unload_assets(t_assets *assets)
{
    UnloadTexture(assets->player);
    UnloadTexture(assets->block);
    UnloadTexture(assets->spike);
    for (int i = 0; i < BTN_COUNT; i++)
        UnloadTexture(assets->buttons[i]);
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