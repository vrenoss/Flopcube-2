#include "editor_ui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define WHEEL_R 140
#define WHEEL (Vector2){290, 270}
#define SLIDER (Rectangle){150, 440, 280, 30}
#define FIELD (Rectangle){600, 250, 200, 56}

// roue des couleurs (teinte = angle, saturation = rayon) et luminosite
static int color_picker(t_lvl *lvl,Color original)
{
    static Texture2D wheel;
    static int drag;    // 1 : roue, 2 : luminosite
    Vector2 m = GetMousePosition();
    Vector3 hsv = ColorToHSV(lvl->bg);

    if (!wheel.id)
    {
        Image img = GenImageColor(2 * WHEEL_R, 2 * WHEEL_R, BLANK);

        for (int y = 0; y < 2 * WHEEL_R; y++)
            for (int x = 0; x < 2 * WHEEL_R; x++)
            {
                float dx = x - WHEEL_R;
                float dy = y - WHEEL_R;
                float r = sqrtf(dx * dx + dy * dy) / WHEEL_R;

                if (r <= 1)
                    ImageDrawPixel(&img, x, y, ColorFromHSV(
                        fmodf(atan2f(dy, dx) * RAD2DEG + 360, 360), r, 1));
            }
        wheel = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        drag = CheckCollisionPointCircle(m, WHEEL, WHEEL_R) ? 1
            : CheckCollisionPointRec(m, SLIDER) ? 2 : 0;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        drag = 0;
    if (drag == 1)
    {
        float dx = m.x - WHEEL.x;
        float dy = m.y - WHEEL.y;

        lvl->bg = ColorFromHSV(fmodf(atan2f(dy, dx) * RAD2DEG + 360, 360),
            fminf(1, sqrtf(dx * dx + dy * dy) / WHEEL_R),
            hsv.z < 0.15f ? 1 : hsv.z);
    }
    if (drag == 2)
        lvl->bg = ColorFromHSV(hsv.x, hsv.y,
            fminf(1, fmaxf(0, (m.x - SLIDER.x) / SLIDER.width)));
    hsv = ColorToHSV(lvl->bg);
    DrawTexture(wheel, WHEEL.x - WHEEL_R, WHEEL.y - WHEEL_R, WHITE);
    float a = hsv.x * DEG2RAD;
    Vector2 dot = {WHEEL.x + cosf(a) * hsv.y * WHEEL_R,
        WHEEL.y + sinf(a) * hsv.y * WHEEL_R};

    DrawCircleLinesV(dot, 9, BLACK);
    DrawCircleLinesV(dot, 7, WHITE);
    DrawRectangleGradientH(SLIDER.x, SLIDER.y, SLIDER.width, SLIDER.height,
        BLACK, ColorFromHSV(hsv.x, hsv.y, 1));
    DrawRectangle(SLIDER.x + hsv.z * SLIDER.width - 3, SLIDER.y - 4, 6,
        SLIDER.height + 8, RAYWHITE);
    DrawRectangle(150, 490, 120, 50, lvl->bg);
    DrawRectangleLines(150, 490, 120, 50, RAYWHITE);
    if (gd_button((Rectangle){290, 490, 140, 50}, "Default", 22, 0))
    {
        lvl->bg = original;
        return 1;
    }
    return drag != 0;
}

static void set_offset(t_lvl *lvl, double value)
{
    value = value > 0 ? fmin(value, 3600) : 0;
    lvl->music_offset = round(value * 1000) / 1000;
}

// champ des secondes (point ou virgule) et boutons -/+
static int offset_field(t_lvl *lvl)
{
    static char text[16];
    static int len;
    static int typing;
    static const float steps[] = {-1, -0.1f, 0.1f, 1};
    static const char *labels[] = {"-1", "-0.1", "+0.1", "+1"};
    int over = CheckCollisionPointRec(GetMousePosition(), FIELD);
    int c;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        typing = over;
        if (over)    // clic : on retape la valeur
            text[len = 0] = '\0';
    }
    while ((c = GetCharPressed()) > 0)
        if (typing && len < 8 && ((c >= '0' && c <= '9')
                || c == '.' || c == ','))
        {
            text[len++] = c == ',' ? '.' : c;
            text[len] = '\0';
            set_offset(lvl, atof(text));
        }
    if (typing && len && IsKeyPressed(KEY_BACKSPACE))
    {
        text[--len] = '\0';
        set_offset(lvl, atof(text));
    }
    for (int i = 0; i < 4; i++)
        if (gd_button((Rectangle){816 + i * 90, 253, 82, 50}, labels[i], 24, 0))
        {
            set_offset(lvl, lvl->music_offset + steps[i]);
            typing = 0;
        }
    DrawRectangleRec(FIELD, RAYWHITE);
    DrawRectangleLinesEx(FIELD, 4, typing ? ORANGE : YELLOW_UI);
    text_draw(typing ? TextFormat("%s_", text)
        : TextFormat("%.7g s", lvl->music_offset), 616, 263, 30, BLACK);
    int done = typing && IsKeyPressed(KEY_ENTER);

    if (done)
        typing = 0;
    return (typing || done);
}

void level_menu(t_app *app)
{
    static const char *speeds[] = {"1x", "2x", "3x", "0.5x"};
    static const char *modes[] = {"Cube", "Ship", "Ball", "Wave", "UFO", "Robot"};
    t_lvl *lvl = app->lvl;

    DrawRectangle(0, 0, SCREEN_X, SCREEN_Y, Fade(BLACK, 0.75f));
    if (app->level_menu==2)
    {
        t_lvl picker = {0};
        int found=0, changed=0;
        text_draw("Selection color",145,60,32,YELLOW_UI);
        for (size_t i=0;i<lvl->nb_obj;i++)
        {
            t_obj *o=lvl->objs[i];
            if (!o->selected) continue;
            if (!found)
            {
                picker.bg=o->color;
                changed=color_picker(&picker,o->type==OBJ_COLOR?SKYBLUE:WHITE);
                found=1;
            }
            if (changed)
                o->color=picker.bg;
        }
        if (gd_button((Rectangle){490,610,300,60},"Done",30,0) || IsKeyPressed(KEY_ESCAPE))
            app->level_menu=0;
        return;
    }
    text_draw("Level settings", 490, 30, 46, YELLOW_UI);
    text_draw("Background color", 165, 90, 26, RAYWHITE);
    color_picker(lvl,BG_DEFAULT);
    text_draw("Music (click to change)", 600, 100, 26, RAYWHITE);
    if (gd_button((Rectangle){600, 135, 560, 50}, lvl->music[0]
            ? GetFileNameWithoutExt(lvl->music) : "No music", 24, 0))
        music_next(lvl->music, 1);
    text_draw("Music starts at (seconds)", 600, 215, 26, RAYWHITE);
    offset_field(lvl);
    text_draw("Starting speed", 600, 340, 26, RAYWHITE);
    for (int i = 0; i < 4; i++)
        if (gd_button((Rectangle){600 + i * 114, 375, 104, 50}, speeds[i], 24,
                lvl->start_speed == i))
            lvl->start_speed = i;
    text_draw("Starting gamemode", 600, 455, 26, RAYWHITE);
    for (int i = 0; i < 6; i++)
        if (gd_button((Rectangle){600 + i * 97, 490, 91, 50}, modes[i], 24,
                lvl->start_mode == i))
            lvl->start_mode = i;
    if (gd_button((Rectangle){490, 610, 300, 60}, "Done", 30, 0)
        || IsKeyPressed(KEY_ESCAPE))
        app->level_menu = 0;
}
