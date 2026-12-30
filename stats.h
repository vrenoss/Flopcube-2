#ifndef STATS_H
#define STATS_H

#include "lvl.h"

# define SAVE_DIR "save"

typedef struct s_stats
{
    int                 attempts;
    int                 best;       // pourcentage en mode normal
    int                 practice;   // pourcentage en mode practice
    unsigned long long  hash;       // objets du niveau quand le record a ete fait
} t_stats;

void stats_account(const char *name);
const char *stats_folder(void);
t_stats stats_read(const char *lvl_path);
t_stats stats_load(const char *lvl_path, const t_lvl *lvl);
void    stats_save(const char *lvl_path, const t_stats *stats);

#endif
