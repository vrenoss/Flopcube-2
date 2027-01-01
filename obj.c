#include "effects.h"
#include "slope.h"
#include "obj.h"
#include <stdlib.h>

// img et hit : x, y, largeur, hauteur en fraction d'une case
static const t_def g_defs[OBJ_COUNT] = {
    [OBJ_OLD_SAW] = {"Saw",1,{0,0,1,1},{.09,.09,.82,.82},TEX_SAW,KIND_SOLID},
    [OBJ_OLD_PINK] = {"Pink saw",1,{0,0,1,1},{.09,.09,.82,.82},TEX_SAW_PINK,KIND_SOLID},
    [OBJ_OLD_GOLD] = {"Gold saw",1,{0,0,1,1},{.09,.09,.82,.82},TEX_SAW_GOLD,KIND_SOLID},
    // Collision measurements use a 30-unit grid. Keep the v7 IDs for old replays.
    [OBJ_SAW]={"Small saw",1,{-5./30,-5./30,40./30,40./30},{.1,.1,.8,.8},TEX_SAW,KIND_SOLID},
    [OBJ_SAW_PINK]={"Medium saw",1,{-.5,-.5,2,2},{-.22,-.22,1.44,1.44},TEX_SAW_PINK,KIND_SOLID},
    [OBJ_SAW_GOLD]={"Large saw",1,{-27.5/30,-27.5/30,85./30,85./30},{-17.3/30,-17.3/30,64.6/30,64.6/30},TEX_SAW_GOLD,KIND_SOLID},
    [OBJ_FLAT]={"Low spikes",1,{0,.75,1,.25},{.35,.775,.3,.2},TEX_FLAT,KIND_SOLID},
    [OBJ_PIT]={"Ground spikes",1,{0,.6,1,.4},{.35,.62,.3,.36},TEX_FLAT,KIND_SOLID},
    [OBJ_OLD_FLAT] = {"Flat spikes",1,{0,.75,1,.25},{.06,.84,.88,.16},TEX_FLAT,KIND_SOLID},
    [OBJ_WHITE] = {"White deco",0,{0,0,1,1},{0,0,0,0},TEX_WHITE,KIND_SOLID},
    [OBJ_MOVE] = {"Move",0,{0,0,1,1},{0,0,0,0},TEX_MOVE,KIND_SOLID},
    [OBJ_ALPHA] = {"Alpha",0,{0,0,1,1},{0,0,0,0},TEX_ALPHA,KIND_SOLID},
    [OBJ_ROTATE] = {"Rotate",0,{0,0,1,1},{0,0,0,0},TEX_ROTATE,KIND_SOLID},
    [OBJ_TOGGLE] = {"Toggle",0,{0,0,1,1},{0,0,0,0},TEX_TOGGLE,KIND_SOLID},
    [OBJ_ORB_RED] = {"Orb Red",0,{0,0,1,1},{-.1,-.1,1.2,1.2},TEX_ORB_RED,KIND_ORB_RED},
    [OBJ_ORB_PURPLE] = {"Orb Purple",0,{0,0,1,1},{-.1,-.1,1.2,1.2},TEX_ORB_PURPLE,KIND_ORB_PURPLE},
    [OBJ_PAD_RED] = {"Pad Red",0,{0,0,1,1},{.08,.87,.84,.13},TEX_PAD_RED,KIND_PAD_RED},
    [OBJ_PAD_PURPLE] = {"Pad Purple",0,{0,0,1,1},{.08,.87,.84,.13},TEX_PAD_PURPLE,KIND_PAD_PURPLE},
    [OBJ_PORTAL_ROBOT] = {"Portal Robot",0,{0,-1,1,2},{.15,-1,.7,2},TEX_PORTAL_ROBOT,KIND_PORTAL_ROBOT},
    [OBJ_COLOR] = {"Color",0,{0,0,1,1},{0,0,0,0},TEX_BLOCK1,KIND_COLOR},
    [OBJ_SPEED_HALF] = {"Speed 0.5x",0,{0,0,1,1},{.1,0,.8,1},TEX_SPEED_HALF,KIND_SPEED_HALF},
    [OBJ_MINI] = {"Mini",0,{0,-1,1,2},{.15,-1,.7,2},TEX_PORTAL_MINI,KIND_MINI},
    [OBJ_FULL] = {"Full size",0,{0,-1,1,2},{.15,-1,.7,2},TEX_PORTAL_FULL,KIND_FULL},
    [OBJ_SLOPE] = {"Slope 1x1", 0, {0,0,1,1}, {0,0,1,1}, TEX_SLOPE_1, KIND_SLOPE},
    [OBJ_SLOPE_LONG] = {"Slope 2x1", 0, {0,0,2,1}, {0,0,2,1}, TEX_SLOPE_LONG_1, KIND_SLOPE},
    [OBJ_SLOPE_MIRROR] = {"Slope 2x1 mirror", 0, {0,0,2,1}, {0,0,2,1}, TEX_SLOPE_LONG_1, KIND_SLOPE},
    [OBJ_SLOPE_2] = {"Slope 1x1 - 2", 0, {0,0,1,1}, {0,0,1,1}, TEX_SLOPE_2, KIND_SLOPE},
    [OBJ_SLOPE_LONG_2] = {"Slope 2x1 - 2", 0, {0,0,2,1}, {0,0,2,1}, TEX_SLOPE_LONG_2, KIND_SLOPE},
    [OBJ_BLOCK1] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK1, KIND_SOLID},
    [OBJ_BLOCK2] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK2, KIND_SOLID},
    [OBJ_BLOCK3] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK3, KIND_SOLID},
    [OBJ_BLOCK4] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK4, KIND_SOLID},
    [OBJ_BLOCK5] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK5, KIND_SOLID},
    [OBJ_BLOCK6] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK6, KIND_SOLID},
    [OBJ_BLOCK7] = {"block", 0, {0, 0, 1, 1}, {0, 0, 0, 0}, TEX_BLOCK7, KIND_SOLID},
    [OBJ_BLOCK8] = {"block", 0, {0, 0, 1, 1}, {0, 0, 1, 1}, TEX_BLOCK8, KIND_SOLID},
    [OBJ_SPIKE] = {"spike", 1, {0, 0, 1, 1}, {0.4, 0.3, 0.2, 0.4}, TEX_SPIKE, KIND_SOLID},
    [OBJ_SLAB] = {"slab", 0, {0, 0, 1, 1}, {0, 0.5, 1, 0.5}, TEX_SLAB, KIND_SOLID},
    [OBJ_PAD_YELLOW] = {"yellow pad", 0, {0, 0, 1, 1},
        {0.08, 0.87, 0.84, 0.13}, TEX_PAD_YELLOW, KIND_PAD_YELLOW},
    [OBJ_PAD_BLUE] = {"blue pad", 0, {0, 0, 1, 1},
        {0.08, 0.87, 0.84, 0.13}, TEX_PAD_BLUE, KIND_PAD_BLUE},
    [OBJ_ORB_YELLOW] = {"yellow orb", 0, {0, 0, 1, 1},
        {-0.1, -0.1, 1.2, 1.2}, TEX_ORB_YELLOW, KIND_ORB_YELLOW},
    [OBJ_ORB_GREEN] = {"Green orb", 0, {0,0,1,1},
        {-0.1,-0.1,1.2,1.2}, TEX_ORB_GREEN, KIND_ORB_GREEN},
    [OBJ_ORB_BLACK] = {"Black orb", 0, {0,0,1,1},
        {-0.1,-0.1,1.2,1.2}, TEX_ORB_BLACK, KIND_ORB_BLACK},
    [OBJ_ORB_BLUE] = {"blue orb", 0, {0, 0, 1, 1},
        {-0.1, -0.1, 1.2, 1.2}, TEX_ORB_BLUE, KIND_ORB_BLUE},
    [OBJ_PORTAL_INVERT] = {"gravity portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_INVERT, KIND_PORTAL_INVERT},
    [OBJ_PORTAL_NORMAL] = {"normal portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_NORMAL, KIND_PORTAL_NORMAL},
    [OBJ_PORTAL_CUBE] = {"cube portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_CUBE, KIND_PORTAL_CUBE},
    [OBJ_PORTAL_SHIP] = {"ship portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_SHIP, KIND_PORTAL_SHIP},
    [OBJ_PORTAL_BALL] = {"ball portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_BALL, KIND_PORTAL_BALL},
    [OBJ_PORTAL_WAVE] = {"wave portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_WAVE, KIND_PORTAL_WAVE},
    [OBJ_PORTAL_UFO] = {"ufo portal", 0, {0, -1, 1, 2},
        {0.15, -1, 0.7, 2}, TEX_PORTAL_UFO, KIND_PORTAL_UFO},
    [OBJ_STARTPOS] = {"startpos", 0, {0, 0, 1, 1}, {0, 0, 0, 0},
        TEX_STARTPOS, KIND_STARTPOS},
    [OBJ_SPEED_1] = {"speed 1x", 0, {0, 0, 1, 1},
        {0.1, 0, 0.8, 1}, TEX_SPEED_1, KIND_SPEED_1},
    [OBJ_SPEED_2] = {"speed 2x", 0, {0, 0, 1, 1},
        {0.1, 0, 0.8, 1}, TEX_SPEED_2, KIND_SPEED_2},
    [OBJ_SPEED_3] = {"speed 3x", 0, {0, 0, 1, 1},
        {0.1, 0, 0.8, 1}, TEX_SPEED_3, KIND_SPEED_3},
};

const t_def *obj_def(t_type type)
{
    return &g_defs[type];
}

// place une partie (en fractions de case) dans la case, apres rotation
Rectangle obj_rect(double x, double y, double size, Rectangle part, int rot)
{
    for (int i = 0; i < (rot & OBJ_ROT_MASK); i++)
        part = (Rectangle){1 - part.y - part.height, part.x,
            part.height, part.width};
    return (Rectangle){x + part.x * size, y + part.y * size,
        part.width * size, part.height * size};
}

int obj_rotate(int orientation, int turn)
{
    int flags = orientation & (OBJ_FLIP_X | OBJ_FLIP_Y);
    if (turn & 1)
        flags = ((flags & OBJ_FLIP_X) << 1) | ((flags & OBJ_FLIP_Y) >> 1);
    return flags | ((orientation + turn) & OBJ_ROT_MASK);
}

Rectangle obj_hit_rect(t_type type, double x, double y, double size, int rot)
{
    const t_def *d = obj_def(type);
    Rectangle image = obj_rect(x, y, size, d->img, rot);
    Rectangle hit = obj_rect(x, y, size, d->hit, rot);
    if (rot & OBJ_FLIP_X)
        hit.x = 2 * image.x + image.width - hit.x - hit.width;
    if (rot & OBJ_FLIP_Y)
        hit.y = 2 * image.y + image.height - hit.y - hit.height;
    return hit;
}

static void sprite(Color tint, double extra, t_type type, int rot, double x, double y, double size,
    t_assets *assets, float alpha)
{
    const t_def *d = obj_def(type);
    Rectangle r = obj_rect(x, y, size, d->img, rot);
    // meme centre, mais taille d'avant rotation : la texture tourne ensuite
    double w = d->img.width * size;
    double h = d->img.height * size;
    Rectangle dst = {r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h};

    if (type == OBJ_SPEED_HALF && !assets->objs[d->tex].id)
    {
        Vector2 c={x+size*.5,y+size*.5};
        DrawCircleV(c,size*.45,Fade(BLACK,alpha));
        DrawLineEx((Vector2){x+.66*size,y+.21*size},(Vector2){x+.31*size,c.y},size*.14,Fade(ORANGE,alpha));
        DrawLineEx((Vector2){x+.31*size,c.y},(Vector2){x+.66*size,y+.79*size},size*.14,Fade(ORANGE,alpha));
        return;
    }
    if (type == OBJ_COLOR)
    {
        DrawRectangleRec(r, Fade(BLACK,alpha));
        for (int i=0;i<3;i++)
            DrawRectangleRec((Rectangle){x+size*(.08+i*.28),y+.08*size,.28*size,.84*size},
                Fade(i==0?RED:i==1?GREEN:BLUE,alpha));
        return;
    }
    if (type>=OBJ_ORB_RED && type<=OBJ_PORTAL_ROBOT && !assets->objs[d->tex].id)
    {
        Color color=Fade(type==OBJ_ORB_RED || type==OBJ_PAD_RED ? RED : VIOLET,alpha);
        Vector2 c={r.x+r.width/2,r.y+r.height/2};
        if (type==OBJ_PORTAL_ROBOT)
        {
            DrawEllipse(c.x,c.y,r.width*.45,r.height*.49,Fade(ORANGE,alpha));
            DrawEllipse(c.x,c.y,r.width*.36,r.height*.43,Fade(BLACK,alpha));
            DrawRectangle(c.x-size*.2,c.y-size*.2,size*.4,size*.4,Fade(GOLD,alpha));
            DrawRectangle(c.x-size*.32,c.y-size*.15,size*.09,size*.45,Fade(ORANGE,alpha));
        }
        else if (type==OBJ_ORB_RED || type==OBJ_ORB_PURPLE)
        {
            DrawCircleV(c,size*.42,Fade(WHITE,alpha));
            DrawCircleV(c,size*.38,color);
            DrawCircleV(c,size*.29,Fade(BLACK,alpha));
            DrawCircleV(c,size*.23,color);
        }
        else
        {
            Rectangle pad=obj_hit_rect(type,x,y,size,rot);
            DrawRectangleRec(pad,color);
            DrawRectangleLinesEx(pad,size*.025,Fade(WHITE,alpha));
        }
        return;
    }
    if ((type==OBJ_MINI || type==OBJ_FULL) && !assets->objs[d->tex].id) {
        Color c=Fade(type==OBJ_MINI ? PINK : LIME,alpha);
        int cx=r.x+r.width/2, cy=r.y+r.height/2;
        DrawEllipse(cx,cy,r.width*.45,r.height*.49,c);
        DrawEllipse(cx,cy,r.width*.36,r.height*.43,Fade(BLACK,alpha));
        int side=size*(type==OBJ_MINI?.23:.53);
        DrawRectangle(cx-side/2,cy-side/2,side,side,c);
        return;
    }
    if ((d->kind == KIND_ORB_GREEN || d->kind == KIND_ORB_BLACK)
        && !assets->objs[d->tex].id)
    {
        draw_special_orb(d->kind, r, alpha, rot);
        return;
    }
    if (d->kind == KIND_SLOPE && !assets->objs[d->tex].id)
    {
        draw_slope(slope_shape(r, type, rot), alpha, 0);
        return ;
    }
    // sans portal_ufo.png : un anneau orange dessine par le code
    if (d->kind == KIND_PORTAL_UFO && !assets->objs[d->tex].id)
    {
        DrawEllipseLines(dst.x + w / 2, dst.y + h / 2, w * 0.4f, h * 0.48f,
            Fade(ORANGE, alpha));
        DrawEllipseLines(dst.x + w / 2, dst.y + h / 2, w * 0.32f, h * 0.44f,
            Fade(ORANGE, alpha));
        DrawCircle(dst.x + w / 2, dst.y + h / 2, w * 0.15f, Fade(ORANGE, alpha));
        return ;
    }
    Texture2D tex = assets->objs[d->tex];
    int angle = rot & OBJ_ROT_MASK;
    int flip_x = rot & ((angle & 1) ? OBJ_FLIP_Y : OBJ_FLIP_X);
    int flip_y = rot & ((angle & 1) ? OBJ_FLIP_X : OBJ_FLIP_Y);
    if (type == OBJ_SLOPE_MIRROR)
        flip_x = !flip_x;
    Vector2 origin = {w / 2, h / 2};
    dst.x += origin.x;
    dst.y += origin.y;
    if (tex.id)
        DrawTexturePro(tex, (Rectangle){0, 0, tex.width * (flip_x ? -1 : 1),
            tex.height * (flip_y ? -1 : 1)}, dst, origin, angle * 90.0f + extra, Fade(tint, alpha));
    else if (type < OBJ_OLD_SAW)
        DrawRectanglePro(dst, origin, angle * 90.0f, Fade(d->deadly ? RED : GREEN, alpha));
}

void draw_obj_alpha(t_type type,int rot,double x,double y,double size,t_assets *assets,float alpha)
{
    sprite(WHITE,0,type,rot,x,y,size,assets,alpha);
}

void draw_instance(const t_obj *o,t_assets *assets,float fade,double time)
{
    double spin = IS_SAW(o->type) ? time*((o->type==OBJ_SAW_PINK || o->type==OBJ_OLD_PINK)?-210:165) : 0;
    if (!o->disabled && o->alpha>0)
        sprite(o->color,o->angle+spin,o->type,o->rot,o->x,o->y,o->w,assets,fade*o->alpha);
}

void draw_obj(t_type type, int rot, double x, double y, double size,
    t_assets *assets)
{
    draw_obj_alpha(type, rot, x, y, size, assets, 1);
}

t_obj *create_obj(double x, double y, double size, t_type type, int rot)
{
    t_obj *obj = calloc(1,sizeof(t_obj));

    if (!obj)
        return NULL;
    obj->x = x;
    obj->y = y;
    obj->w = size;
    obj->h = size;
    obj->type = type;
    obj->rot = rot;
    obj->color = type==OBJ_COLOR ? SKYBLUE : WHITE;
    obj->alpha = 1;
    if (IS_EVENT(type)) {
        obj->target=1;
        obj->duration=1000;
        if(type==OBJ_MOVE)obj->dx=10;
        if(type==OBJ_ROTATE)obj->degrees=90;
    }
    obj->selected = 0;
    obj->used = 0;
    return obj;
}

int group_count(const t_obj *o){
    return o->group ? 1+(o->extra?(int)o->extra->count:0) : 0;
}
int group_at(const t_obj *o,int i){
    return i?o->extra->ids[i-1]:o->group;
}
void groups_retain(t_obj *o){
    if(o->extra)o->extra->refs++;
}
void groups_release(t_obj *o){
    if(o->extra && !--o->extra->refs)free(o->extra);
    o->extra=NULL;
}
void obj_free(t_obj *o){
    if(o)groups_release(o);
    free(o);
}
// Keep the first ID inline. Allocate a sorted tail only for multi-group objects.
int group_edit(t_obj *o,int id,int add){
    if(id<1 || id>65535)return 0;
    int n=group_count(o),at=0;
    while(at<n && group_at(o,at)<id)at++;
    if((at<n && group_at(o,at)==id)==add)return 0;
    int size=n+(add?1:-1);
    GroupList *tail=NULL;
    if(size>1){
        tail=malloc(sizeof *tail+(size-1)*sizeof *tail->ids);
        if(!tail)return -1;
        tail->refs=1;tail->count=size-1;
    }
    int first=0;
    for(int i=0;i<size;i++){
        int v=add && i==at?id:group_at(o,i<at?i:i+(add?-1:1));
        if(i)tail->ids[i-1]=v;else first=v;
    }
    groups_release(o);
    o->group=first;o->extra=tail;
    return 1;
}
