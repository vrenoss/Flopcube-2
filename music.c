#include "music.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Music g_music;
static int g_playing;

void music_stop(void)
{
    if (!g_playing)
        return ;
    StopMusicStream(g_music);
    UnloadMusicStream(g_music);
    g_playing = 0;
}

// repart du debut ; un nom vide ou un fichier absent donne le silence
void music_start(const char *name)
{
    music_stop();
    if (!name[0] || !IsAudioDeviceReady()
        || !FileExists(TextFormat(MUSIC_DIR "/%s", name)))
        return ;
    g_music = LoadMusicStream(TextFormat(MUSIC_DIR "/%s", name));
    if (!IsMusicValid(g_music))
        return ;
    PlayMusicStream(g_music);
    g_playing = 1;
}

void music_update(void)
{
    if (g_playing)
        UpdateMusicStream(g_music);
}

// passe au fichier suivant (step = 1) ou precedent (-1) ; "" = aucune musique
void music_next(char *name, int step)
{
    FilePathList files = {0};
    const char *list[128] = {""};
    int count = 1;
    int current = 0;

    if (DirectoryExists(MUSIC_DIR))
        files = LoadDirectoryFiles(MUSIC_DIR);
    for (unsigned int i = 0; i < files.count && count < 128; i++)
    {
        const char *file = GetFileName(files.paths[i]);

        if (!IsFileExtension(file, ".mp3;.ogg;.wav")
            || strlen(file) >= MUSIC_NAME)
            continue ;
        // liste triee : le meme ordre sur tous les ordinateurs
        int pos = count++;

        while (pos > 1 && strcmp(list[pos - 1], file) > 0)
        {
            list[pos] = list[pos - 1];
            pos--;
        }
        list[pos] = file;
    }
    for (int i = 0; i < count; i++)
        if (strcmp(list[i], name) == 0)
            current = i;
    snprintf(name, MUSIC_NAME, "%s", list[(current + step + count) % count]);
    UnloadDirectoryFiles(files);
}

void music_pause(int paused)
{
    if (!g_playing)
        return ;
    if (paused)
        PauseMusicStream(g_music);
    else
        ResumeMusicStream(g_music);
}

// la musique boucle : au-dela de sa duree on revient au debut
void music_seek(double seconds)
{
    if (!g_playing || seconds <= 0)
        return ;
    float length = GetMusicTimeLength(g_music);

    SeekMusicStream(g_music, length > 0 ? fmod(seconds, length) : seconds);
    UpdateMusicStream(g_music);
}

void music_once(void)
{
    g_music.looping = false;
}

double music_length(void)
{
    return (g_playing ? GetMusicTimeLength(g_music) : 0);
}

double music_time(void)
{
    if (!g_playing || !IsMusicStreamPlaying(g_music))
        return (-1);
    return (GetMusicTimePlayed(g_music));
}
