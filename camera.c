#include "app.h"
#include <math.h>

// fenetre (en pixels ecran) ou le cube bouge sans entrainer la camera
#define CUBE_TOP 190
#define CUBE_BOTTOM 470
#define CAM_SPEED 7.0

void reset_camera(t_app *app)
{
    app->cam_y = GROUND_Y;
    app->cam_goal = GROUND_Y;
}

// cube : suit avec une zone morte. ship, ball, wave : fixe entre sol et plafond
static void update_goal(t_app *app, double player_y)
{
    t_player *p = app->player;

    if (p->mode != MODE_CUBE)
    {
        app->cam_goal = (p->floor_y + p->ceil_y) / 2 - SCREEN_Y / 2.0
            + GROUND_Y;
        return ;
    }
    double on_screen = player_y - app->cam_goal + GROUND_Y;

    if (on_screen < CUBE_TOP)
        app->cam_goal = player_y + GROUND_Y - CUBE_TOP;
    else if (on_screen + p->size > CUBE_BOTTOM)
        app->cam_goal = player_y + p->size + GROUND_Y - CUBE_BOTTOM;
    if (app->cam_goal > GROUND_Y)
        app->cam_goal = GROUND_Y;
}

// place la camera d'un coup sur le joueur (startpos)
void snap_camera(t_app *app)
{
    update_goal(app, app->player->y);
    app->cam_y = app->cam_goal;
}

Camera2D play_camera(t_app *app, double player_x, double player_y, double dt)
{
    update_goal(app, player_y);
    // lissage identique quel que soit le nombre d'images par seconde
    app->cam_y += (app->cam_goal - app->cam_y) * (1 - exp(-CAM_SPEED * dt));
    return (Camera2D){
        .offset = {PLAYER_SCREEN_X, GROUND_Y},
        .target = {player_x, app->cam_y},
        .zoom = 1.0f
    };
}

// decor du fond, qui defile plus lentement que le niveau
void draw_background(t_app *app, double player_x)
{
    Texture2D bg = app->assets.bg;

    if (bg.id)
    {
        Color color = app->lvl->bg;
        // couleur par defaut : l'image reste telle quelle
        Color tint = ColorToInt(color) == ColorToInt(BG_DEFAULT) ? WHITE : color;

        // image repetee, a la hauteur de l'ecran
        float w = (float)bg.width * SCREEN_Y / bg.height;
        float x0 = -fmod(player_x * 0.12, w);
        float y0 = fmod((GROUND_Y - app->cam_y) * 0.12, SCREEN_Y);

        for (float x = x0; x < SCREEN_X; x += w)
            for (float y = y0 - SCREEN_Y; y < SCREEN_Y; y += SCREEN_Y)
                DrawTexturePro(bg, (Rectangle){0, 0, bg.width, bg.height},
                    (Rectangle){x, y, w, SCREEN_Y}, (Vector2){0, 0}, 0, tint);
        return ;
    }
    double shift_x = fmod(player_x * 0.12, 320);
    double shift_y = fmod((GROUND_Y - app->cam_y) * 0.12, 320);

    for (int i = -1; i < 6; i++)
        for (int j = -2; j < 4; j++)
        {
            float x = i * 320 - shift_x;
            float y = j * 320 + shift_y;

            DrawRectangle(x + 8, y + 8, 196, 196, Fade(RAYWHITE, 0.04f));
            DrawRectangle(x + 212, y + 8, 100, 100, Fade(RAYWHITE, 0.025f));
            DrawRectangle(x + 8, y + 212, 304, 100, Fade(RAYWHITE, 0.03f));
        }
}

// repete ground.png a partir du bord ; dir = 1 vers le bas, -1 vers le haut
static void tile_ground(Texture2D tex, double left, double edge, int dir)
{
    float h = screen_pos_y(GROUND_HEIGHT);
    float w = h * tex.width / tex.height;
    Rectangle src = {0, 0, tex.width, tex.height * dir};

    for (double x = floor(left / w) * w; x < left + 3 * SCREEN_X; x += w)
        for (int row = 0; row < 5; row++)
        {
            double y = dir > 0 ? edge + row * h : edge - (row + 1) * h;

            DrawTexturePro(tex, src, (Rectangle){x, y, w, h},
                (Vector2){0, 0}, 0, WHITE);
        }
}

// sol, et plafond pour les modes enfermes (a appeler dans BeginMode2D)
void draw_bounds(t_app *app, double player_x)
{
    t_player *p = app->player;
    double left = player_x - SCREEN_X;
    double tile = screen_pos_x(200);
    double floor_y = p->mode == MODE_CUBE ? GROUND_Y : p->floor_y;

    if (app->assets.ground.id)
    {
        tile_ground(app->assets.ground, left, floor_y, 1);
        if (p->mode != MODE_CUBE)
            tile_ground(app->assets.ground, left, p->ceil_y, -1);
        return ;
    }
    DrawRectangle(left, floor_y, 3 * SCREEN_X, 4 * SCREEN_Y, YELLOW_UI);
    for (double x = floor(left / tile) * tile; x < left + 3 * SCREEN_X; x += tile)
        DrawRectangle(x, floor_y, 4, SCREEN_Y, YELLOW_HOVER);
    DrawRectangle(left, floor_y, 3 * SCREEN_X, 3, RAYWHITE);
    if (p->mode == MODE_CUBE)
        return ;
    DrawRectangle(left, p->ceil_y - SCREEN_Y, 3 * SCREEN_X, SCREEN_Y,
        YELLOW_UI);
    for (double x = floor(left / tile) * tile; x < left + 3 * SCREEN_X; x += tile)
        DrawRectangle(x, p->ceil_y - SCREEN_Y, 4, SCREEN_Y, YELLOW_HOVER);
    DrawRectangle(left, p->ceil_y - 3, 3 * SCREEN_X, 3, RAYWHITE);
}
