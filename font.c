#include "font.h"
#include "screen.h"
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
// chaque lettre danse comme le 2 : couleurs, sauts, balancement, pirouette
static void dancing_text(const char *text, float y, float size, float age)
{
    float t = GetTime();
    float grow = age < 0.25f ? 0.3f + 2.8f * age : 1;    // surgit
    float s = size * grow * (1 + 0.08f * sinf(t * 6));
    float x = (SCREEN_X - MeasureTextEx(g_font, text, s, 4).x) / 2;

    for (int i = 0; text[i]; i++)
    {
        char letter[2] = {text[i], '\0'};
        Vector2 m = MeasureTextEx(g_font, letter, s, 1);
        // une pirouette a l'apparition, lettre apres lettre
        float turn = age * 2.5f - i * 0.1f;
        float flip = turn > 0 && turn < 1 ? cosf(turn * 2 * PI) : 1;
        Vector2 pos = {x + m.x / 2, y - 14 * fabsf(sinf(t * 5 + i * 0.5f))};
        Color color = ColorFromHSV(fmodf(t * 180 + i * 25, 360), 0.9f, 0.95f);
        Rectangle src = GetGlyphAtlasRec(g_font, text[i]);
        float h = s * src.height / g_font.baseSize;
        float w = h * src.width / src.height * fabsf(flip);

        x += m.x + 4;
        if (text[i] == ' ')
            continue ;
        if (flip < 0)
            src.width = -src.width;
        DrawTexturePro(g_font.texture, src,
            (Rectangle){pos.x + 4, pos.y + 4, w, h},
            (Vector2){w / 2, h / 2}, 12 * sinf(t * 6 + i), Fade(BLACK, 0.6f));
        DrawTexturePro(g_font.texture, src, (Rectangle){pos.x, pos.y, w, h},
            (Vector2){w / 2, h / 2}, 12 * sinf(t * 6 + i), color);
    }
}

void draw_new_best(int percent, float age, float y)
{
    dancing_text("NEW BEST!", y, 70, age);
    dancing_text(TextFormat("%d%%", percent), y + 110, 120, age);
}

void text_spin(const char *text, Vector2 center, int size, float angle,
    Color color)
{
    Vector2 m = MeasureTextEx(g_font, text, size, 1);

    DrawTextPro(g_font, text, center, (Vector2){m.x / 2, m.y / 2}, angle,
        size, 1, color);
}
