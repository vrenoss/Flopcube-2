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
    community_open(&a);assert(tab==HOME && !req);
    navigate(6);assert(tab==6 && !req);
    navigate(8);assert(tab==8 && !req && !profile);
    navigate(ACCOUNT);assert(!req);
    strcpy(login,"NetworkTest");strcpy(password,"example-long-password");
    auth("register");wait_response(&a);assert(*session);
    strcpy(a.lvl_path,"tests/fixtures/Jonctions.lvl");
    t_lvl *l=load_lvl(a.lvl_path);assert(l);
    a.custom=1;a.lvl=l;
    open_card(&a,SELECT,0);
    assert(!custom_error && !custom_verified(&a));
    community_restart();
    double end=0;
    for(size_t i=0;i<l->nb_obj;i++) if(l->objs[i]->x>end)end=l->objs[i]->x;
    double x=PLAYER_SCREEN_X;
    do{
        x+=screen_pos_x(SPEED_1)*(1.0/PHYSICS_HZ);
        community_record(0);
    }while(x<=end+SCREEN_X/2);
    a.practice=1;community_finish(&a);assert(!ready);a.practice=0;
    a.assisted=1;community_finish(&a);assert(!ready);a.assisted=0;
    a.startpos=1;community_finish(&a);assert(!ready);a.startpos=0;
    community_finish(&a);assert(custom_verified(&a));
    community_restart();assert(!ready);
    memset(keys,0xff,sizeof keys);
    open_card(&a,SELECT,0);assert(custom_verified(&a));
    snapshot[bytes-1]^=1;
    publish();assert(!ready && !req);
    restore_replay();assert(!ready);
    open_card(&a,SELECT,0);assert(custom_verified(&a));
    custom_publish(&a);wait_response(&a);
    assert(a.screen==COMMUNITY && tab==3);
    puts("Play Custom verification, saved replay, changed version and publication OK");
    a.lvl=NULL;
    assert(cJSON_GetArraySize(rows)==1 && !ready);
    selected=0;vid=num(cJSON_GetArrayItem(rows,0),"vid");
    send_request(DOWNLOAD,TextFormat("/play/%d",vid),NULL,0);wait_response(&a);
    assert(a.lvl && lvl_hash(l)==lvl_hash(a.lvl));
    for(int i=0;i<3;i++){
        fetch_board(i,0);wait_response(&a);
        assert(cJSON_GetArraySize(board_rows)==1 && num(cJSON_GetArrayItem(board_rows,0),"score")==100);
    }
    board_open=0;
    const char *map="community/Jonctions_1.lvl";
    t_stats record={18,73,91,18446744073709551615ULL};
    stats_save(map,&record);start_sync();wait_response(&a);
    assert(!sync_failed && stats_read(map).best==73);
    stats_save(map,&(t_stats){0});start_sync();wait_response(&a);
    assert(!sync_failed && stats_read(map).best==73 && stats_read(map).practice==91);
    open_comments(cJSON_GetArrayItem(rows,0));wait_response(&a);
    cJSON *body=cJSON_CreateObject();
    cJSON_AddStringToObject(body,"text","Très bien !");
    json_post(WRITE_COMMENT,"/comments/1",body);wait_response(&a);
    assert(cJSON_GetArraySize(comments)==1);
    discussion=0;
    act("dislike");wait_response(&a);
    assert(num(cJSON_GetArrayItem(rows,0),"dislikes")==1);
    free_lvl(l);free_lvl(a.lvl);free(a.player);
    tab=10;page=0;
    for(creator_board=0;creator_board<2;creator_board++){
        refresh();wait_response(&a);
        assert(cJSON_GetArraySize(rows)==1);
        assert(!strcmp(str(cJSON_GetArrayItem(rows,0),"name"),"NetworkTest"));
    }
    navigate(HOME);assert(!req);
    int pages[]={0,1,2,3,7,8,10};
    for(int i=0;i<7;i++){
        navigate(pages[i]);wait_response(&a);
        assert(!*msg && tab==pages[i]);
    }
    show_profile("NetworkTest");wait_response(&a);
    assert(profile && parent_tab==10 && tab==8);
    navigate(5);assert(!req && tab==5);
    puts("Hub, offline, explore, players, publish and rankings OK");
    community_close();puts("C client -> server -> replay -> download OK");
}
