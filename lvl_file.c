int replace_file(const char *from, const char *to);
#include "lvl.h"
#include "screen.h"
#include "player.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
** Format .lvl binaire, little-endian :
**   "FCLV" | version u16 | nombre d'objets u32 | CRC32 des objets u32
**   puis, en version 2, 7 octets par objet :
**     x u32 | hauteur u16 (en dixiemes de case, 0 = sol) | type u8
**   en version 3, puis : fond r g b | longueur u8 | nom de la musique
**   (le CRC32 couvre alors aussi cette fin)
**   en version 4, puis : debut de la musique (ms) u32 | vitesse u8 | mode u8
**   version 5 : 8 octets par objet, octet final = bits miroir X et Y
**   version 1 (encore lue) : colonne u16 | ligne u8 | type u8
**   octet type : 6 bits de type, puis 2 bits de rotation (poids forts)
*/
#define VERSION 6
#define START 6     // v4 : debut musique en ms u32, vitesse u8, mode u8
#define META 4      // r, g, b, longueur du nom
#define OBJ_SIZE 12 // v6 : x et bas en 1/40 de case, miroirs, taille en quarts, RGB
#define HEADER 14
#define MAX_OBJS 100000

static void put(uint8_t *out, uint32_t value, int bytes)
{
    for (int i = 0; i < bytes; i++)
        out[i] = (value >> (8 * i)) & 0xFF;
}

static uint32_t get(const uint8_t *in, int bytes)
{
    uint32_t value = 0;

    for (int i = 0; i < bytes; i++)
        value |= (uint32_t)in[i] << (8 * i);
    return value;
}

static uint32_t crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    }
    return ~crc;
}

// renvoie NULL si le fichier est absent ou abime
t_lvl *load_lvl(const char *path)
{
    FILE *file = fopen(path, "rb");
    uint8_t head[HEADER];
    uint8_t *data = NULL;
    t_lvl *lvl = NULL;
    double b = screen_pos_x(100);
    uint32_t count, version, size;
    size_t got, len, extra = 0;

    if (!file)
        return (NULL);
    if (fread(head, 1, HEADER, file) != HEADER || memcmp(head, "FCLV", 4)
        || (version = get(head + 4, 2)) < 1 || version > VERSION
        || (count = get(head + 6, 4)) > MAX_OBJS)
        goto end;
    size = version == 1 ? 4 : version < 5 ? 7 : version == 5 ? 8 : OBJ_SIZE;
    len = (size_t)count * size;
    data = malloc(len + META + MUSIC_NAME + START);
    if (!data)
        goto end;
    got = fread(data, 1, len + META + MUSIC_NAME + START, file);
    if (version >= 3)
    {
        if (got < len + META || data[len + 3] >= MUSIC_NAME
            || got < len + META + data[len + 3])
            goto end;
        extra = META + data[len + 3];
        if (version >= 4)
            extra += START;
        if (got < len + extra)
            goto end;
    }
    if (got < len || crc32(data, len + extra) != get(head + 10, 4))
        goto end;
    lvl = create_lvl("lvl");
    if (lvl && version >= 3)
    {
        lvl->bg = (Color){data[len], data[len + 1], data[len + 2], 255};
        memcpy(lvl->music, data + len + META, data[len + 3]);
        lvl->music[data[len + 3]] = '\0';
    }
    if (lvl && version >= 4)
    {
        const uint8_t *in = data + len + extra - START;

        lvl->music_offset = get(in, 4) / 1000.0f;
        lvl->start_speed = in[4] < 4 ? in[4] : 0;
        lvl->start_mode = in[5] <= MODE_ROBOT ? in[5] : 0;
    }
    for (uint32_t i = 0; lvl && i < count; i++)
    {
        const uint8_t *in = data + i * size;
        double col = version == 1 ? get(in, 2) : get(in, 4) / 10.0;
        double row = version == 1 ? in[2] : get(in + 4, 2) / 10.0;
        uint8_t byte = in[version == 1 ? 3 : 6];
        t_type type = (byte & 0x3F) < OBJ_COUNT ? (byte & 0x3F) : OBJ_BLOCK1;

        double scale = 1;
        if (version == 6)
        {
            if (in[8] < 1 || in[8] > 8 || (byte & 63) >= OBJ_COUNT)
            {
                free_lvl(lvl);
                lvl = NULL;
                goto end;
            }
            col = get(in, 4) / 40.0;
            row = get(in+4, 2) / 40.0;
            scale = in[8] / 4.0;
        }
        t_obj *o = create_obj(col*b, GROUND_Y-(row+scale)*b, b*scale,
                type, (byte >> 6) | (version >= 5 ? in[7] & 12 : 0));
        if (!o) { free_lvl(lvl); lvl=NULL; goto end; }
        if (version == 6) o->color = (Color){in[9],in[10],in[11],255};
        add_obj(o, lvl);
    }
end:
    free(data);
    fclose(file);
    return (lvl);
}

// ecrit dans un fichier temporaire puis renomme : pas de niveau a moitie ecrit
int save_lvl(const t_lvl *lvl, const char *path)
{
    size_t len = lvl->nb_obj * OBJ_SIZE;
    size_t name = strlen(lvl->music);
    size_t total = len + META + name + START;
    uint8_t *data = malloc(total);
    uint8_t head[HEADER] = "FCLV";
    double b = screen_pos_x(100);
    char tmp[512];
    FILE *file;
    int ok;

    if (!data)
        return (0);
    for (size_t i = 0; i < lvl->nb_obj; i++)
    {
        t_obj *o = lvl->objs[i];

        uint8_t *out = data + i * OBJ_SIZE;

        put(out, (uint32_t)lround(o->x / b * 40), 4);
        put(out + 4, (uint32_t)lround((GROUND_Y - o->y - o->w) / b * 40), 2);
        out[6] = o->type | ((o->rot & OBJ_ROT_MASK) << 6);
        out[7] = o->rot & (OBJ_FLIP_X | OBJ_FLIP_Y);
        out[8] = lround(o->w * 4 / b);
        out[9] = o->color.r;
        out[10] = o->color.g;
        out[11] = o->color.b;
    }
    data[len] = lvl->bg.r;
    data[len + 1] = lvl->bg.g;
    data[len + 2] = lvl->bg.b;
    data[len + 3] = name;
    memcpy(data + len + META, lvl->music, name);
    put(data + total - START, (uint32_t)lround(lvl->music_offset * 1000.0), 4);
    data[total - 2] = lvl->start_speed;
    data[total - 1] = lvl->start_mode;
    put(head + 4, VERSION, 2);
    put(head + 6, lvl->nb_obj, 4);
    put(head + 10, crc32(data, total), 4);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    file = fopen(tmp, "wb");
    ok = file && fwrite(head, 1, HEADER, file) == HEADER
        && fwrite(data, 1, total, file) == total;
    if (file && fclose(file) != 0)
        ok = 0;
    free(data);
    return (ok && replace_file(tmp, path) == 0);
}
