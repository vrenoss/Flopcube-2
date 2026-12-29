#include "../community.c"
#include <assert.h>

static void wait_response(t_app *a){
    for(int i=0;req && i<1000;i++){poll_request(a);if(req)curl_multi_poll(multi,NULL,0,10,NULL);}
    if(*msg) fprintf(stderr,"%s\n",msg);
    assert(!req);
}
int main(void){
    t_app a={0};
    a.player=create_player(0,0,screen_pos_y(100));
    strcpy(login,"NetworkTest");strcpy(password,"example-long-password");
    auth("register");wait_response(&a);assert(*session);
    strcpy(path,"lvl/custom/Jonctions.lvl");strcpy(title,"Jonctions");
    bytes=read_map(snapshot);
    t_lvl *l=load_lvl(path);assert(l);
    double end=0;
    for(size_t i=0;i<l->nb_obj;i++) if(l->objs[i]->x>end)end=l->objs[i]->x;
    double x=PLAYER_SCREEN_X;
    do{
        x+=screen_pos_x(SPEED_1)*(1.0/PHYSICS_HZ);
        community_record(0);
    }while(x<=end+SCREEN_X/2);
    ready=1;publish();wait_response(&a);
    assert(cJSON_GetArraySize(rows)==1 && !ready);
    selected=0;vid=num(cJSON_GetArrayItem(rows,0),"vid");
    send_request(DOWNLOAD,TextFormat("/play/%d",vid),NULL,0);wait_response(&a);
    assert(a.lvl && lvl_hash(l)==lvl_hash(a.lvl));
    free_lvl(l);free_lvl(a.lvl);free(a.player);
    community_close();puts("C client -> server -> replay -> download OK");
}
