#ifndef APP_H
#define APP_H

// seuls les niveaux de CUSTOM_DIR sont modifiables
# define OFFICIAL_DIR "lvl/official"
# define CUSTOM_DIR "lvl/custom"

# define YELLOW_UI CLITERAL(Color){0xFF, 0xD8, 0x00, 0xFF}
# define DARK_BG CLITERAL(Color){0x1A, 0x1A, 0x2E, 0xFF}
# define YELLOW_HOVER CLITERAL(Color){0xD9, 0xB8, 0x00, 0xFF}

#include <stdlib.h>
#include "raylib.h"
#include "player.h"
#include "lvl.h"
#include "collision.h"
#include "keys.h"
#include "font.h"

typedef enum e_screen { MENU, SELECT, NAMING, EDITOR, PLAY, KEYS_MENU, QUIT } t_screen;

typedef struct s_app
{
    t_screen    screen;
    t_screen    back;           // ecran ou revenir apres une partie
    t_assets    assets;
    t_player    *player;
    t_lvl       *lvl;
    char        name[32];       // nom du niveau edite
    const char  *message;
    double      accumulator;
    double      scroll;         // defilement de l'editeur et de la liste
    double      scroll_y;       // hauteur de la vue de l'editeur
    t_type      tool;
    int         rot;            // rotation de l'objet a poser
    int         painting;
    float       edit_zoom;      // zoom de l'editeur
    int         selecting;      // Maj + glisser en cours
    Vector2     select_start;   // coin de la zone, en coordonnees du niveau
    int         custom;         // onglet affiche dans PLAY
    int         hitboxes;
    double      cam_y;          // hauteur de la camera en jeu
    double      cam_goal;
    unsigned long long saved_hash; // niveau tel que sauvegarde
    int         confirm;        // fenetre "non sauvegarde" ouverte
    int         quit_after;     // on voulait fermer le jeu
    int         res;            // resolution choisie
} t_app;

int     button(t_app *app, t_btn id, Rectangle r, const char *label);
void    menu_screen(t_app *app);
void    select_screen(t_app *app);
void    naming_screen(t_app *app);
void    editor_screen(t_app *app);
int     editor_unsaved(t_app *app);
void    play_screen(t_app *app);
void    keys_screen(t_app *app);
void    start_play(t_app *app, t_screen back);
void    reset_camera(t_app *app);
Camera2D play_camera(t_app *app, double player_x, double player_y, double dt);
void    draw_background(t_app *app, double player_x);
void    draw_bounds(t_app *app, double player_x);

#endif
