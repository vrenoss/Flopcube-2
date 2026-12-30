int replace_file(const char *from, const char *to);
#include "stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char folder[96]=SAVE_DIR;
void stats_account(const char *name)
{
    snprintf(folder,sizeof folder,"%s",SAVE_DIR);
    if(!name || !*name || strlen(name)>24 ||
       strspn(name,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=strlen(name))return;
    MakeDirectory(SAVE_DIR);
    snprintf(folder,sizeof folder,SAVE_DIR "/player_%s",name);
    MakeDirectory(folder);
}
const char *stats_folder(void){return folder;}

// un fichier par niveau : save/official_nom.sav ou save/custom_nom.sav
static const char *stats_path(const char *lvl_path)
{
    const char *dir = GetFileName(GetDirectoryPath(lvl_path));

    return (TextFormat("%s/%s_%s.sav", !strcmp(dir,"custom") ? SAVE_DIR : folder, dir,
            GetFileNameWithoutExt(lvl_path)));
}

t_stats stats_read(const char *lvl_path)
{
    t_stats s = {0};
    FILE *file = fopen(stats_path(lvl_path), "r");

    if (!file)
        return (s);
    if (fscanf(file, "%d %d %d %llu", &s.attempts, &s.best, &s.practice,
            &s.hash) != 4)
        s = (t_stats){0};
    fclose(file);
    return (s);
}

void stats_save(const char *lvl_path, const t_stats *s)
{
    char path[600];
    char tmp[610];
    FILE *file;

    MakeDirectory(SAVE_DIR);
    snprintf(path, sizeof path, "%s", stats_path(lvl_path));
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    file = fopen(tmp, "w");
    if (!file)
        return ;
    fprintf(file, "%d %d %d %llu\n", s->attempts, s->best, s->practice, s->hash);
    if (fclose(file) == 0)
        replace_file(tmp, path);
}

// si les objets du niveau ont change, les records repartent de zero
t_stats stats_load(const char *lvl_path, const t_lvl *lvl)
{
    t_lvl objects = *lvl;
    t_obj **kept = malloc((lvl->nb_obj + 1) * sizeof *kept);
    t_stats s = stats_read(lvl_path);
    unsigned long long hash;

    objects.bg = BG_DEFAULT;      // le fond et la musique ne comptent pas
    objects.music[0] = '\0';
    if (!kept)
        return (s);
    objects.objs = kept;
    objects.nb_obj = 0;
    for (size_t i = 0; i < lvl->nb_obj; i++)
        if (lvl->objs[i]->type != OBJ_STARTPOS)
            kept[objects.nb_obj++] = lvl->objs[i];
    hash = lvl_hash(&objects);
    free(kept);
    if (s.hash != hash)
    {
        s.best = 0;
        s.practice = 0;
        s.hash = hash;
    }
    return (s);
}
