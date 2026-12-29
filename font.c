#include "font.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Font g_font;
static char g_splash[128] = "Flopcube !";

// garde une ligne au hasard, chaque ligne ayant la meme chance
static void load_splash(void)
{
    FILE *file = fopen("assets/splash.txt", "r");
    char line[128];
    int count = 0;

    if (!file)
        return ;
    while (fgets(line, sizeof line, file))
    {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] && GetRandomValue(1, ++count) == 1)
            strcpy(g_splash, line);
    }
    fclose(file);
}

void load_font(void)
{
    int chars[224];    // ASCII + accents

    for (int i = 0; i < 224; i++)
        chars[i] = 32 + i;
    g_font = FileExists(FONT_FILE)
        ? LoadFontEx(FONT_FILE, 64, chars, 224) : GetFontDefault();
    SetTextureFilter(g_font.texture, TEXTURE_FILTER_BILINEAR);
    load_splash();
}

void unload_font(void)
{
    UnloadFont(g_font);
}

void text_draw(const char *text, int x, int y, int size, Color color)
{
    DrawTextEx(g_font, text, (Vector2){x, y}, size, 1, color);
}

int text_width(const char *text, int size)
{
    return MeasureTextEx(g_font, text, size, 1).x;
}

// un "2" anime, centre sur (x, y)
void draw_dancing_two(float x, float y)
{
    float t = GetTime();
    Rectangle src = GetGlyphAtlasRec(g_font, '2');
    float height = 90 * (1 + 0.3f * sinf(t * 3));      // grossit, rapetisse
    float flip = cosf(t * 2.5f);                       // de 1 a -1
    float width = height * src.width / src.height * fabsf(flip);
    Rectangle dst = {x + 8 * sinf(t * 4),              // balancement
        y - 15 * fabsf(sinf(t * 5)), width, height};   // petits sauts
    Color color = ColorFromHSV(fmodf(t * 180, 360), 0.9f, 0.95f);

    if (flip < 0)
        src.width = -src.width;                        // image en miroir
    DrawTexturePro(g_font.texture, src, dst,
        (Vector2){width / 2, height / 2}, 20 * sinf(t * 6), color);
}

// phrase jaune penchee qui pulse, centree sur (x, y)
void draw_splash(float x, float y)
{
    float size = 24;
    Vector2 m = MeasureTextEx(g_font, g_splash, size, 1);

    if (m.x > 300)        // les longues phrases sont reduites
        size *= 300 / m.x;
    size *= 1 + 0.08f * fabsf(sinf(GetTime() * 6));
    m = MeasureTextEx(g_font, g_splash, size, 1);

    Vector2 origin = {m.x / 2, m.y / 2};

    // l'ombre, puis le texte
    DrawTextPro(g_font, g_splash, (Vector2){x + 2, y + 2},
        origin, -15, size, 1, DARKBROWN);
    DrawTextPro(g_font, g_splash, (Vector2){x, y},
        origin, -15, size, 1, GOLD);
}