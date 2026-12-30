#ifndef KEYS_H
#define KEYS_H

# define KEYS_FILE "keys.cfg"
# define SLOTS 3    // touches par action

// ajouter les nouvelles actions a la fin, juste avant ACT_COUNT
typedef enum e_action
{
    ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT, ACT_SCROLL_LEFT,
    ACT_SCROLL_RIGHT, ACT_ROTATE, ACT_DELETE, ACT_SAVE, ACT_HITBOX,
    ACT_TEST, ACT_JUMP, ACT_FULLSCREEN,
    ACT_CHECKPOINT, ACT_UNCHECKPOINT, ACT_NOCLIP, ACT_RESPAWN, ACT_COUNT
} t_action;

int     action_down(t_action a);
int     action_pressed(t_action a);
int     action_repeat(t_action a);  // appui, puis repetition si maintenu
void    load_keys(void);
void    load_preferences(void);
void    toggle_vsync(void);
int     show_fps(void);
int     keys_capturing(void);

#endif
