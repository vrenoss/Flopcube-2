#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#endif
#include "community.h"
#include "editor_ui.h"
#include "cJSON.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

enum { LIST=1, AUTH, PLAY_MAP, POST_MAP, ACTION, DOWNLOAD, PROFILE, FRIEND, SCORE };
static const char *tabs[]={"all","approved","popular","mine","mod","","","friends","all","all"};
static const char *labels[]={"Recent","Approved","Popular","Mine","Review","Publish","Offline","Friends","Profile","Creator"};
static char login[25],password[97],query[40],session[80],account[25],msg[160];
static int mod,tab,page,focus,filter,selected=-1,rate=5,mode,vid;
static cJSON *rows,*profile;
static char person[25],creator[25],search_name[25],reward[64];
static int online_card, card_rating;

static CURLM *multi;
static CURL *req;
static struct curl_slist *headers;
static char reply[160000];
static size_t received;
static unsigned char keys[432000],snapshot[66000],packet[500000];
static int length,ready,bytes;
static char title[32],path[512];

static void note(const char *s){snprintf(msg,sizeof msg,"%.110s",s);}
static size_t receive(char *p,size_t size,size_t n,void *unused)
{
    (void)unused;
    if(size*n>=sizeof reply-received) return 0;
    memcpy(reply+received,p,size*n);
    received+=size*n;
    reply[received]=0;
    return size*n;
}
static void release(void)
{
    if(req){
        curl_multi_remove_handle(multi,req);
        curl_easy_cleanup(req);
        curl_slist_free_all(headers);
        headers=NULL; req=NULL;
    }
}
void community_close(void)
{
    release();
    if(multi){curl_multi_cleanup(multi);curl_global_cleanup();multi=NULL;}
    cJSON_Delete(profile);profile=NULL;
    cJSON_Delete(rows);rows=NULL;
}
static void send_request(int op,const char *url,const void *data,int n)
{
    if(req) return;
    const char *host = getenv("FLOPCUBE_API");
    if (!host || !*host)
        host = "https://desktop-95db5db.tail215519.ts.net";
    if(strncmp(host,"https://",8) && strcmp(host,"http://127.0.0.1:8000")){
        note("Use HTTPS or the default localhost address");return;
    }
    char target[1024],auth[128];
    snprintf(target,sizeof target,"%s%s",host,url);
    if(!multi){curl_global_init(CURL_GLOBAL_DEFAULT);multi=curl_multi_init();}
    req=curl_easy_init();
    if(!req || !multi){if(req)curl_easy_cleanup(req);req=NULL;note("Network unavailable");return;}
    mode=op; received=0; reply[0]=0;
    if(*session && op!=AUTH){
        snprintf(auth,sizeof auth,"Authorization: Bearer %s",session);
        headers=curl_slist_append(headers,auth);
    }
    if(data){
        headers=curl_slist_append(headers,op==AUTH?"Content-Type: application/json":"Content-Type: application/octet-stream");
        curl_easy_setopt(req,CURLOPT_POSTFIELDSIZE,(long)n);
        curl_easy_setopt(req,CURLOPT_COPYPOSTFIELDS,(const char*)data);
    }
    curl_easy_setopt(req,CURLOPT_HTTPHEADER,headers);
    curl_easy_setopt(req,CURLOPT_URL,target);
#if defined(_WIN32) && defined(CURLSSLOPT_NATIVE_CA)
    curl_easy_setopt(req,CURLOPT_SSL_OPTIONS,CURLSSLOPT_NATIVE_CA);
#endif
    curl_easy_setopt(req,CURLOPT_WRITEFUNCTION,receive);
    curl_easy_setopt(req,CURLOPT_CONNECTTIMEOUT,5L);
    curl_easy_setopt(req,CURLOPT_TIMEOUT,30L);
    curl_multi_add_handle(multi,req);
    note(op==POST_MAP?"Checking replay on server...":"Connecting...");
}
static void fetch_profile(void){
    if(*person)send_request(PROFILE,TextFormat("/profile/%s?page=%d",person,page),NULL,0);
}
static void show_profile(const char *name){
    snprintf(person,sizeof person,"%s",name);
    search_name[0]=0;
    tab=8;page=focus=0;selected=-1;
    cJSON_Delete(profile);profile=NULL;
    fetch_profile();
}
static void refresh(void)
{
    selected=-1;
    cJSON_Delete(rows); rows=NULL;
    send_request(LIST,TextFormat("/levels?tab=%s&page=%d&q=%s&difficulty=%d&creator=%s",tabs[tab],page,query,filter,tab==9?creator:""),NULL,0);
}
static int num(cJSON *r,const char *key){
    cJSON *v=cJSON_GetObjectItem(r,key);return cJSON_IsNumber(v)?v->valueint:0;
}
static const char *str(cJSON *r,const char *key){
    char *s=cJSON_GetStringValue(cJSON_GetObjectItem(r,key));return s?s:"";
}
static void poll_request(t_app *a)
{
    if(!req)return;
    int running,left;
    curl_multi_perform(multi,&running);
    CURLMsg *event=curl_multi_info_read(multi,&left);
    if(!event)return;
    long status=0;
    curl_easy_getinfo(req,CURLINFO_RESPONSE_CODE,&status);
    int ok=event->data.result==CURLE_OK;
    release();
    if(mode==SCORE)snprintf(reward,sizeof reward,"Score not confirmed");
    if(!ok){note("Cannot reach server. Check FLOPCUBE_API or start the API.");return;}
    if(status!=200){
        cJSON *err=cJSON_Parse(reply);
        note(status==429?"Too many requests. Wait one minute.":*str(err,"detail")?str(err,"detail"):"Request failed");
        cJSON_Delete(err);return;
    }
    note("");
    if(mode==PLAY_MAP || mode==DOWNLOAD){
        char file[128];
        if(!DirectoryExists("community"))MakeDirectory("community");
        const char *label=str(cJSON_GetArrayItem(rows,selected),"title");
        if(!*label || strlen(label)>31 || strspn(label,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=strlen(label)){
            note("Invalid title");return;
        }
        snprintf(file,sizeof file,"community/%s_%d.lvl",label,vid);
        if(!SaveFileData(file,reply,(int)received)){note("Cannot write file");return;}
        t_lvl *l=load_lvl(file);
        if(!l || find_startpos(l) || strpbrk(l->music,"/\\:") || strstr(l->music,"..")){
            free_lvl(l);note("Invalid file");return;
        }
        free_lvl(a->lvl);a->lvl=l;
        if(mode==DOWNLOAD){note(file);return;}
        snprintf(a->lvl_path,sizeof a->lvl_path,"%s",file);
        open_card(a,COMMUNITY,1);return;
    }
    cJSON *r=cJSON_Parse(reply);
    if(!r){note("Invalid response");return;}
    if(mode==PROFILE){cJSON_Delete(profile);profile=r;return;}
    if(mode==FRIEND){cJSON_Delete(r);fetch_profile();return;}
    if(mode==SCORE){
        snprintf(reward,sizeof reward,"+%d Flop Points",num(r,"earned"));
        cJSON_Delete(r);return;
    }
    if(mode==LIST){rows=r;if(!cJSON_GetArraySize(rows)) note("No results");return;}
    if(mode==AUTH){
        snprintf(session,sizeof session,"%s",str(r,"token"));
        snprintf(account,sizeof account,"%s",str(r,"name"));
        mod=!strcmp(str(r,"role"),"admin")||!strcmp(str(r,"role"),"mod");
        focus=tab=page=filter=0;query[0]=0;
    }
    if(mode==POST_MAP){ready=0;tab=3;page=filter=0;query[0]=0;}
    cJSON_Delete(r);refresh();
}
void community_open(t_app *a){
    a->screen=COMMUNITY;tab=page=filter=focus=0;query[0]=0;refresh();
}
void community_restart(void){length=ready=0;reward[0]=0;}
void community_record(int down){
    if(length<(int)sizeof keys) keys[length++]=(unsigned char)down;
    else length=sizeof keys+1;
}
static int read_map(unsigned char *dst){
    FILE *f=fopen(path,"rb");if(!f)return 0;
    int size=(int)fread(dst,1,sizeof snapshot,f);fclose(f);
    return size<(int)sizeof snapshot?size:0;
}
void community_finish(t_app *a){
    if(a->back!=VERIFY){
        if(!a->practice && !a->noclip && !a->startpos && *session && card_rating &&
           length>0 && length<=(int)sizeof keys){
            if(a->back==COMMUNITY && online_card)
                send_request(SCORE,TextFormat("/finish/rated/%d",vid),keys,length);
            else if(a->back==SELECT && !a->custom){
                char *name=curl_easy_escape(NULL,GetFileNameWithoutExt(a->lvl_path),0);
                if(name)send_request(SCORE,TextFormat("/finish/official/%s",name),keys,length);
                curl_free(name);
            }
        }
        return;
    }
    ready=!a->practice && !a->startpos && length>0 && length<=(int)sizeof keys;
    note(ready?"Verified! Click Publish to send this version.":"Verification requires normal mode, no StartPos, max 10 min.");
}
static void publish(void){
    if(!*session){note("Log in first");return;}
    if(read_map(packet+4)!=bytes || memcmp(packet+4,snapshot,bytes)){
        ready=0;note("Level edited. Verify again.");return;
    }
    for(int i=0;i<4;i++)packet[i]=(bytes>>(8*i))&255;
    memcpy(packet+4+bytes,keys,length);
    send_request(POST_MAP,TextFormat("/publish/%s",title),packet,4+bytes+length);
}
static int btn(int x,int y,int w,const char *s,int active){
    return gd_button((Rectangle){x,y,w,44},s,21,active);
}
static void field(int x,int y,int w,int id,char *buf,int max,const char *hint){
    Rectangle box={x,y,w,44};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),box))focus=id;
    int n=strlen(buf);
    if(focus==id){
        int c;
        while((c=GetCharPressed())>0)
            if(n<max && c<127 && (isalnum(c)||c=='_'||c=='-'||(id==2&&c>=32))){
                buf[n++]=c;buf[n]=0;
            }
        if(IsKeyPressed(KEY_BACKSPACE)&&n)buf[--n]=0;
    }
    char mask[100];memset(mask,'*',n);mask[n]=0;
    DrawRectangleRec(box,(Color){42,48,77,255});
    DrawRectangleLinesEx(box,2,focus==id?YELLOW_UI:GRAY);
    const char *v=id==2?mask:buf;
    while(text_width(v,20)>w-22)v++;
    text_draw(n?v:hint,x+10,y+10,20,n?WHITE:LIGHTGRAY);
}
static void auth(const char *cmd){
    cJSON *j=cJSON_CreateObject();
    cJSON_AddStringToObject(j,"name",login);
    cJSON_AddStringToObject(j,"password",password);
    char *s=cJSON_PrintUnformatted(j);
    send_request(AUTH,TextFormat("/auth/%s",cmd),s,strlen(s));
    free(s);cJSON_Delete(j);memset(password,0,sizeof password);
}
static void offline(t_app *a){
    if (!DirectoryExists("community")){
        text_draw("Download a level to play offline.",55,210,24,WHITE);return;
    }
    FilePathList files=LoadDirectoryFilesEx("community",".lvl",false);
    for(int i=0;i<6 && page*6+i<(int)files.count;i++){
        const char *file=files.paths[page*6+i];
        if(btn(55,210+i*55,680,GetFileNameWithoutExt(file),0)){
            t_lvl *l=load_lvl(file);
            if(!l || strpbrk(l->music,"/\\:") || strstr(l->music,"..")){
                free_lvl(l);note("Invalid file");break;
            }
            free_lvl(a->lvl);a->lvl=l;
            snprintf(a->lvl_path,sizeof a->lvl_path,"%s",file);
            open_card(a,COMMUNITY,0);break;
        }
    }
    if(page && btn(55,578,150,"Previous",0))page--;
    if((int)files.count>(page+1)*6 && btn(355,578,150,"Next",0))page++;
    UnloadDirectoryFiles(files);
}
static void local(t_app *a){
    FilePathList files=LoadDirectoryFilesEx(CUSTOM_DIR,".lvl",false);
    text_draw("Finish a saved level in normal mode. Editing it requires a new run.",55,193,23,WHITE);
    for(int i=0;i<6 && page*6+i<(int)files.count;i++){
        const char *file=files.paths[page*6+i];
        const char *name=GetFileNameWithoutExt(file);
        if(btn(55,235+53*i,580,TextFormat("Verify    %s",name),0)){
            ready=0;
            if(strlen(name)>31 || strspn(name,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=strlen(name)){
                note("Use letters, numbers, - or _ in level name");break;
            }
            snprintf(title,sizeof title,"%s",name);
            snprintf(path,sizeof path,"%s",file);
            bytes=read_map(snapshot);
            t_lvl *l=bytes?load_lvl(path):NULL;
            if(!l || !l->nb_obj || l->nb_obj>8000 || find_startpos(l) || snapshot[4]!=5){
                free_lvl(l);note("Save again in editor, remove StartPos, 1-8000 objects");break;
            }
            free_lvl(a->lvl);a->lvl=l;note("");start_play(a,VERIFY);break;
        }
    }
    if(ready && btn(680,235,510,TextFormat("Publish   %s",title),1))publish();
    if(page && btn(300,580,135,"Previous",0))page--;
    if((int)files.count>(page+1)*6 && btn(460,580,135,"Next",0))page++;
    UnloadDirectoryFiles(files);
}
static void act(const char *op){
    send_request(ACTION,TextFormat("/action/%d/%s?rating=%d",vid,op,rate),"",0);
}
static void details(void){
    cJSON *r=cJSON_GetArrayItem(rows,selected);
    if(!r)return;
    vid=num(r,"vid");
    DrawRectangle(830,205,398,417,(Color){40,45,73,255});
    text_draw(TextFormat("#%d   v%d   by %s",num(r,"id"),num(r,"rev"),str(r,"owner")),848,222,20,WHITE);
    text_draw(TextFormat("%s    %d likes",str(r,"state"),num(r,"likes")),848,253,20,YELLOW_UI);
    if(!num(r,"hidden")){
        if(btn(847,290,172,"Play",1))send_request(PLAY_MAP,TextFormat("/play/%d",vid),NULL,0);
        if(btn(1030,290,176,"Download",0))send_request(DOWNLOAD,TextFormat("/play/%d",vid),NULL,0);
        if(*session && btn(847,342,172,"Like",0))act("like");
        if(*session && btn(1030,342,176,"Report",0))act("report");
    }
    if(btn(847,351+35,359,"Creator profile",0)){show_profile(str(r,"owner"));return;}
    if(!mod)return;
    text_draw(TextFormat("Difficulty %d/10     Reports %d",rate,num(r,"reports")),848,431,17,WHITE);
    if(btn(847,455,60,"-",0)&&rate>1)rate--;
    if(btn(915,455,60,"+",0)&&rate<10)rate++;
    if(btn(986,455,220,"Approve",1))act("approve");
    if(btn(847,508,172,"Reject",0))act("reject");
    if(btn(1030,508,176,num(r,"hidden")?"Restore":"Hide",0))act(num(r,"hidden")?"restore":"hide");
    if(btn(847,561,359,"Clear reports",0))act("clear");
}
static void profile_panel(void);
void community_screen(t_app *a){
    poll_request(a);
    if(a->screen!=COMMUNITY)return;
    text_draw("COMMUNITY",50,24,40,YELLOW_UI);
    if(mode==SCORE && req)return;
    if(btn(48,652,150,"Back",0)||IsKeyPressed(KEY_ESCAPE)){
        release();a->screen=MENU;memset(password,0,sizeof password);return;
    }
    text_draw(msg,215,662,19,ORANGE);
    if(req)return;
    if(!*session){
        field(340,22,215,1,login,24,"Name (3-24)");
        field(566,22,265,2,password,96,"Password (10+)");
        if(btn(842,22,162,"Log in",0))auth("login");
        if(btn(1015,22,188,"Register",0))auth("register");
    }else{
        text_draw(TextFormat("%s%s",account,mod?"   /   Moderator":""),360,33,23,WHITE);
        if(btn(1020,22,185,"Log out",0)){
            account[0]=session[0]=0;mod=ready=0;community_open(a);return;
        }
    }
    int slot=0;
    for(int i=0;i<9;i++){
        if((i==4&&!mod)||((i==3||i==5||i==7)&&!*session))continue;
        if(btn(45+133*slot++,90,130,labels[i],i==tab)){
            if(i>=3&&i<=5&&!*session){note("Log in to publish");return;}
            tab=i;page=filter=focus=0;query[0]=0;note("");
            if(tab==8)show_profile(account);
            else if(tab<5||tab==7)refresh();
            return;
        }
    }
    if(tab==8){profile_panel();return;}
    if(tab==9 && btn(830,150,398,TextFormat("Profile   /   %s",creator),1)){show_profile(creator);return;}
    if(tab==6){offline(a);return;}
    if(tab==5){local(a);return;}
    field(50,150,360,3,query,31,"Title, author or ID");
    if(btn(420,150,155,"Search",0)|| (focus==3&&IsKeyPressed(KEY_ENTER))){page=0;refresh();return;}
    if(btn(585,150,210,filter?TextFormat("Difficulty %d/10",filter):"All difficulties",0)){
        filter=(filter+1)%11;page=0;refresh();return;
    }
    for(int i=0;i<6;i++){
        cJSON *r=cJSON_GetArrayItem(rows,i);if(!r)break;
        int d=num(r,"rating");
        Rectangle row={50,207+i*60,745,54};
        int hover=CheckCollisionPointRec(GetMousePosition(),row);
        Color ink=hover||selected==i?BLACK:RAYWHITE;
        DrawRectangleRec(row,hover?YELLOW_HOVER:selected==i?YELLOW_UI:(Color){40,45,73,255});
        DrawRectangle(50,row.y,6,54,d?LIME:GRAY);
        text_draw(TextFormat("%.29s",str(r,"title")),69,row.y+2,22,ink);
        text_draw(TextFormat("#%d    by %s",num(r,"id"),str(r,"owner")),69,row.y+29,17,ink);
        text_draw(num(r,"hidden")?"Hidden":d?TextFormat("%d/10",d):"Unrated",500,row.y+15,20,ink);
        text_draw(TextFormat("%d likes",num(r,"likes")),630,row.y+15,20,ink);
        if(hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            selected=i;rate=d?d:5;vid=num(r,"vid");
            if(!num(r,"hidden")){send_request(PLAY_MAP,TextFormat("/play/%d",vid),NULL,0);return;}
        }
    }
    if(page && btn(50,578,150,"Previous",0)){page--;refresh();return;}
    text_draw(TextFormat("Page %d",page+1),235,587,22,WHITE);
    if(cJSON_GetArraySize(rows)>6 && btn(355,578,150,"Next",0)){page++;refresh();return;}
    if(btn(645,578,150,"Refresh",0)){refresh();return;}
    if(selected>=0)details();
    else {
        DrawRectangle(830,207,398,355,(Color){40,45,73,255});
        text_draw(labels[tab],858,233,32,YELLOW_UI);
        text_draw("Select a level for details",858,292,22,RAYWHITE);
        text_draw("and play options.",858,323,22,RAYWHITE);
        text_draw("Rated levels earn Flop Points",858,398,20,SKYBLUE);
        text_draw("on your first normal clear.",858,427,20,SKYBLUE);
        if(*account && btn(858,489,340,"My profile",0))show_profile(account);
    }
}

static void centered(const char *s,int y,int size,Color c){text_draw(s,(SCREEN_X-text_width(s,size))/2,y,size,c);}
void score_poll(t_app *a)
{
    if(mode!=SCORE)return;
    if(req)poll_request(a);
    if(a->screen==PLAY && a->done)
        centered(req?"Checking replay...":reward,590,26,YELLOW_UI);
}

static void profile_panel(void)
{
    field(50,154,350,4,search_name,24,"Player name");
    if(btn(412,154,150,"Find",0)||(focus==4 && IsKeyPressed(KEY_ENTER))){
        if(*search_name)show_profile(search_name);
        return;
    }
    if(*account && btn(993,154,217,"My profile",0)){show_profile(account);return;}
    if(!profile)return;
    DrawRectangle(50,222,548,358,(Color){40,45,73,255});
    text_draw(person,78,246,33,YELLOW_UI);
    text_draw(TextFormat("%d   Flop Points",num(profile,"fp")),78,315,30,WHITE);
    text_draw(TextFormat("%d   Creator Points",num(profile,"cp")),78,365,30,SKYBLUE);
    if(btn(78,440,488,"Published levels",1)){
        snprintf(creator,sizeof creator,"%s",person);
        tab=9;page=filter=focus=0;query[0]=0;refresh();return;
    }
    if(strcmp(account,person)){
        if(!*account)return;
        int sent=num(profile,"sent"),got=num(profile,"received");
        if(btn(78,500,310,sent?(got?"Remove friend":"Cancel request"):got?"Accept request":"Add friend",0))
            send_request(FRIEND,TextFormat("/friend/%s/%s",person,sent?"remove":"add"),"",0);
        if(!sent && got && btn(400,500,165,"Decline",0))
            send_request(FRIEND,TextFormat("/friend/%s/remove",person),"",0);
        return;
    }
    text_draw("Friends & requests",645,226,28,YELLOW_UI);
    cJSON *people=cJSON_GetObjectItem(profile,"people");
    if(!cJSON_GetArraySize(people))text_draw("Find a player above to add a friend.",645,285,22,LIGHTGRAY);
    for(int i=0;i<5;i++){
        cJSON *r=cJSON_GetArrayItem(people,i);
        if(!r)break;
        const char *state=!num(r,"sent")?"Request":num(r,"received")?"Friend":"Sent";
        if(btn(645,274+i*56,560,TextFormat("%s   /   %s",str(r,"name"),state),!num(r,"sent"))){
            show_profile(str(r,"name"));return;
        }
    }
    if(page && btn(645,570,160,"Previous",0)){page--;fetch_profile();}
    if(cJSON_GetArraySize(people)>5 && btn(1045,570,160,"Next",0)){page++;fetch_profile();}
}

static int seconds;
void open_card(t_app *a,t_screen back,int online)
{
    online_card=online;
    a->back=back;a->screen=CARD;a->noclip=0;
    cJSON *r=online?cJSON_GetArrayItem(rows,selected):NULL;
    card_rating=online?(!strcmp(str(r,"state"),"approved")?num(r,"rating"):0):
        (back==SELECT && !a->custom?5:0);
    if(online)seconds=(num(r,"ticks")+PHYSICS_HZ-1)/PHYSICS_HZ;
    else {
        double end=0;
        for(size_t i=0;i<a->lvl->nb_obj;i++)
            if(a->lvl->objs[i]->x>end)end=a->lvl->objs[i]->x;
        seconds=(int)(time_at_x(a->lvl,screen_pos_y(100),end+SCREEN_X/2)+.999);
    }
}
void level_card(t_app *a)
{
    cJSON *r=online_card?cJSON_GetArrayItem(rows,selected):NULL;
    DrawRectangle(202,60,876,590,BLACK);
    DrawRectangle(209,67,862,576,(Color){40,45,73,255});
    const char *name=r?str(r,"title"):GetFileNameWithoutExt(a->lvl_path);
    int size=48;
    while(size>14 && text_width(name,size)>790)size--;
    centered(name,98,size,YELLOW_UI);
    if(r && btn(430,169,420,TextFormat("By %s",str(r,"owner")),0)){
        a->screen=COMMUNITY;show_profile(str(r,"owner"));return;
    }
    if(!r)centered(a->back==COMMUNITY?"Offline":a->custom?"Custom":"Official",176,26,SKYBLUE);
    const char *track=*a->lvl->music?GetFileNameWithoutExt(a->lvl->music):"No music";
    size=26;
    while(size>14 && text_width(track,size)>720)size--;
    centered(TextFormat("Music   /   %s",track),245,size,WHITE);
    for(int i=0;i<3;i++){
        int x=375+265*i;
        const char *label=i==0?"Duration":i==1?"Difficulty":"Flop Points";
        DrawRectangle(x-119,304,238,110,DARK_BG);
        text_draw(label,x-text_width(label,21)/2,317,21,LIGHTGRAY);
        const char *v=i==0?TextFormat("%d:%02d",seconds/60,seconds%60):
            i==1?(card_rating?TextFormat("%d / 10",card_rating):"Unrated"):
            TextFormat("+%d",a->noclip?0:card_rating);
        text_draw(v,x-text_width(v,31)/2,354,31,i==2?YELLOW_UI:WHITE);
    }
    centered(a->noclip?"Training only   /   No records or points":!card_rating?"No points for this level":
        *session?"First verified clear only":"Log in before playing to earn points",442,21,SKYBLUE);
    if(btn(265,522,185,"Back",0)||IsKeyPressed(KEY_ESCAPE)){a->screen=a->back;return;}
    if(btn(470,522,294,a->noclip?"Noclip ON":"Noclip OFF",a->noclip))a->noclip=!a->noclip;
    if(gd_button((Rectangle){784,508,230,72},"PLAY",34,1))start_play(a,a->back);
}
