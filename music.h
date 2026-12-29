#ifndef MUSIC_H
#define MUSIC_H

# define MUSIC_DIR "assets/musics"
# define MUSIC_NAME 64

void    music_start(const char *name);
void    music_stop(void);
void    music_update(void);
void    music_pause(int paused);
void    music_seek(double seconds);
double  music_length(void);  // 0 si aucune musique ne joue
void    music_next(char *name, int step);

#endif
