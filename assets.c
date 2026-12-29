#include "assets.h"
#include "app.h"

static const char *g_buttons[BTN_COUNT] = {
    "play", "editor", "quit", "back", "open", "keys",
    "block", "spike", "save", "level",
    "official", "custom"
};

static const char *g_objs[TEX_COUNT] = {
    "block1", "block2", "block3", "block4", "block5", "block6", "block7", "block8", "spike", "slab",
    "pad_yellow", "pad_blue", "orb_yellow", "orb_blue",
    "portal_invert", "portal_normal"
};

void load_assets(t_assets *assets)
{
    assets->player = LoadTexture("assets/player.png");
    for (int i = 0; i < TEX_COUNT; i++)
        assets->objs[i] = LoadTexture(TextFormat("assets/%s.png", g_objs[i]));
    for (int i = 0; i < BTN_COUNT; i++)
        assets->buttons[i] = LoadTexture(
            TextFormat("assets/ui/%s.png", g_buttons[i]));
}

void unload_assets(t_assets *assets)
{
    UnloadTexture(assets->player);
    for (int i = 0; i < TEX_COUNT; i++)
        UnloadTexture(assets->objs[i]);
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

    DrawTexturePro(tex, src, dst, center, angle, DARK_BG);
}