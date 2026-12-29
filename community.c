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

enum { LIST=1, AUTH, PLAY_MAP, POST_MAP, ACTION, DOWNLOAD };
static const char *tabs[]={"all","approved","popular","mine","mod"};
static const char *labels[]={"Recent","Approved","Popular","My levels","Moderation"};
static char login[25],password[97],query[40],session[80],account[25],msg[160];
static int mod,tab,page,focus,filter,selected=-1,rate=5,mode,vid;
static cJSON *rows;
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
    curl_easy_setopt(req,CURLOPT_WRITEFUNCTION,receive);
    curl_easy_setopt(req,CURLOPT_CONNECTTIMEOUT,5L);
    curl_easy_setopt(req,CURLOPT_TIMEOUT,30L);
    curl_multi_add_handle(multi,req);
    note(op==POST_MAP?"Checking replay on server...":"Connecting...");
}
static void refresh(void)
{
    selected=-1;
    cJSON_Delete(rows); rows=NULL;
    send_request(LIST,TextFormat("/levels?tab=%s&page=%d&q=%s&difficulty=%d",tabs[tab],page,query,filter),NULL,0);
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
        start_play(a,COMMUNITY);return;
    }
    cJSON *r=cJSON_Parse(reply);
    if(!r){note("Invalid response");return;}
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
void community_restart(void){length=ready=0;}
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
    if(a->back!=VERIFY)return;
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
            start_play(a,COMMUNITY);break;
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
    if(!mod)return;
    text_draw(TextFormat("Difficulty %d/10     Reports %d",rate,num(r,"reports")),848,401,21,WHITE);
    if(btn(847,441,60,"-",0)&&rate>1)rate--;
    if(btn(915,441,60,"+",0)&&rate<10)rate++;
    if(btn(986,441,220,"Approve",1))act("approve");
    if(btn(847,496,172,"Reject",0))act("reject");
    if(btn(1030,496,176,num(r,"hidden")?"Restore":"Hide",0))act(num(r,"hidden")?"restore":"hide");
    if(btn(847,551,359,"Clear reports",0))act("clear");
}
void community_screen(t_app *a){
    poll_request(a);
    if(a->screen!=COMMUNITY)return;
    text_draw("COMMUNITY",50,24,40,YELLOW_UI);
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
    for(int i=0;i<7;i++){
        if((i==4&&!mod)||(i==3&&!*session))continue;
        if(btn(45+170*i,90,165,i==6?"Offline":i==5?"Publish":labels[i],i==tab)){
            if(i>=3&&i<=5&&!*session){note("Log in to publish");return;}
            tab=i;page=filter=focus=0;query[0]=0;note("");
            if(tab<5)refresh();
            return;
        }
    }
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
        if(btn(50,210+i*58,745,TextFormat("#%d   %s   /   %s     %s     %d likes",
            num(r,"id"),str(r,"title"),str(r,"owner"),num(r,"hidden")?"Hidden":d?TextFormat("%d/10",d):"Unrated",num(r,"likes")),selected==i)){
            selected=i;rate=d?d:5;
        }
    }
    if(page && btn(50,578,150,"Previous",0)){page--;refresh();return;}
    text_draw(TextFormat("Page %d",page+1),235,587,22,WHITE);
    if(cJSON_GetArraySize(rows)>6 && btn(355,578,150,"Next",0)){page++;refresh();return;}
    if(btn(645,578,150,"Refresh",0)){refresh();return;}
    if(selected>=0)details();
    else text_draw("Select a level to play",855,242,24,LIGHTGRAY);
}
