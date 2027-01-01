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
#include <time.h>

enum { LIST=1, AUTH, PLAY_MAP, POST_MAP, ACTION, DOWNLOAD, PROFILE, FRIEND, SCORE, SYNC_SAVE, COMMENTS, WRITE_COMMENT, LEVEL_RANK };
enum { HOME=11, ACCOUNT };
static const char *tabs[]={"all","approved","popular","mine","mod","","","friends","all","all"};
static const char *labels[]={"Recent","Approved","Popular","Published","Review","Publish","Downloads","Friends feed","Profiles","Creator","Ranks"};
static char login[25],password[97],query[40],session[80],account[25],msg[160];
static int mod,tab,page,focus,filter,selected=-1,rate=5,quality=3,creator_board,mode,vid;
static cJSON *board_rows;
static int board_open,board_tab,board_page,day_best;
static time_t best_day;
static cJSON *rows,*profile,*comments;
static int discussion, comment_page, lid, sync_page, sync_failed;
static char draft[300];
static FilePathList saves;
static unsigned save_pos;
static void clear_batch(void){
    if(saves.paths)UnloadDirectoryFiles(saves);
    saves=(FilePathList){0};
    save_pos=0;
}
static char person[25],creator[25],search_name[25],reward[64];
static int online_card, card_rating, options, bests[6],card_best;
static void load_bests(void){
    for(int i=0;i<6;i++){
        cJSON *item=cJSON_GetArrayItem(rows,i);
        bests[i]=0;
        if(!item)continue;
        const char *name=cJSON_GetStringValue(cJSON_GetObjectItem(item,"title"));
        cJSON *version=cJSON_GetObjectItem(item,"vid");
        if(!name||!cJSON_IsNumber(version)||strlen(name)>31||strpbrk(name,"/\\:"))continue;
        char file[128];
        snprintf(file,sizeof file,"community/%s_%d.lvl",name,version->valueint);
        int value=stats_read(file).best;
        if(value>=0&&value<=100)bests[i]=value;
    }
}

static CURLM *multi;
static CURL *req;
static struct curl_slist *headers;
static char reply[2000001];
static size_t received;
static unsigned char keys[432000],snapshot[2000001],packet[2450000];
static int length,ready,bytes,return_publish;
static const char *custom_error;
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
void community_bests(void){load_bests();}
void community_close(void)
{
    release();
    clear_batch();
    cJSON_Delete(comments);comments=NULL;
    cJSON_Delete(board_rows);board_rows=NULL;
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
        headers=curl_slist_append(headers,(op==AUTH||op==WRITE_COMMENT||op==SYNC_SAVE)?"Content-Type: application/json":"Content-Type: application/octet-stream");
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
static int parent_tab=HOME,parent_page,parent_filter;
static char parent_query[sizeof query];
static void show_profile(const char *name){
    if(tab!=8 && tab!=9){
        parent_tab=tab;
        parent_page=page;
        parent_filter=filter;
        snprintf(parent_query,sizeof parent_query,"%s",query);
    }
    snprintf(person,sizeof person,"%s",name);
    search_name[0]=0;
    tab=8;page=focus=0;selected=-1;
    cJSON_Delete(profile);profile=NULL;
    fetch_profile();
}
static void refresh(void)
{
    if(tab<0 || tab>10 || tab==5 || tab==6 || tab==8)return;
    selected=-1;
    cJSON_Delete(rows); rows=NULL;
    if(tab==10){
        send_request(LIST,TextFormat("/leaderboard?board=%s&page=%d",creator_board?"cp":"fp",page),NULL,0);
        return;
    }
    send_request(LIST,TextFormat("/levels?tab=%s&page=%d&q=%s&difficulty=%d&creator=%s",tabs[tab],page,query,filter,tab==9?creator:""),NULL,0);
}
static int num(cJSON *r,const char *key){
    cJSON *v=cJSON_GetObjectItem(r,key);return cJSON_IsNumber(v)?v->valueint:0;
}
static const char *str(cJSON *r,const char *key){
    char *s=cJSON_GetStringValue(cJSON_GetObjectItem(r,key));return s?s:"";
}
static void json_post(int op,const char *url,cJSON *body)
{
    char *data=cJSON_PrintUnformatted(body);
    if(data)send_request(op,url,data,strlen(data));
    else note("Could not encode request");
    free(data);
    cJSON_Delete(body);
}

static int stage_ok(const char *s)
{
    return (!strncmp(s,"official_",9)||!strncmp(s,"community_",10)) &&
        strlen(s)<=89 && strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ -")==strlen(s);
}

static void sync_batch(void)
{
    cJSON *body=cJSON_CreateObject(),*items=cJSON_AddArrayToObject(body,"records");
    int n=0;
    while(save_pos<saves.count && n<500){
        const char *path=saves.paths[save_pos++];
        const char *stage=GetFileNameWithoutExt(path);
        if(!stage_ok(stage))continue;
        FILE *f=fopen(path,"r");
        if(!f){sync_failed=1;continue;}
        t_stats s={0};
        int ok=fscanf(f,"%d %d %d %llu",&s.attempts,&s.best,&s.practice,&s.hash);
        fclose(f);
        if(ok!=4){sync_failed=1;continue;}
        cJSON *entry=cJSON_CreateObject();
        cJSON_AddStringToObject(entry,"stage",stage);
        cJSON_AddStringToObject(entry,"hash",TextFormat("%llu",s.hash));
        cJSON_AddNumberToObject(entry,"attempts",s.attempts);
        cJSON_AddNumberToObject(entry,"best",s.best);
        cJSON_AddNumberToObject(entry,"practice",s.practice);
        cJSON_AddItemToArray(items,entry);n++;
    }
    json_post(SYNC_SAVE,TextFormat("/sync?page=%d",sync_page),body);
}

static void start_sync(void)
{
    if(!*session || req)return;
    clear_batch();
    sync_page=sync_failed=0;
    saves=LoadDirectoryFilesEx(stats_folder(),".sav",false);
    sync_batch();
}

static void merge_progress(cJSON *r)
{
    const char *stage=str(r,"stage"), *hash=str(r,"hash");
    if(!stage_ok(stage)||!*hash||strlen(hash)>20||strspn(hash,"0123456789")!=strlen(hash))return;
    char file[128],saved[256];
    const char *sep=strchr(stage,'_');
    snprintf(file,sizeof file,"%.*s/%s.lvl",(int)(sep-stage),stage,sep+1);
    t_stats s=stats_read(file);
    unsigned long long h=strtoull(hash,NULL,10);
    if(s.hash && s.hash!=h){
        t_lvl *map=load_lvl(file);
        if(!map)return;
        s=stats_load(file,map);
        free_lvl(map);
        if(s.hash!=h)return;
    }
    s.hash=h;
    if(num(r,"best")>s.best)s.best=num(r,"best");
    if(num(r,"practice")>s.practice)s.practice=num(r,"practice");
    if(num(r,"attempts")>s.attempts)s.attempts=num(r,"attempts");
    if(s.best>100||s.practice>100||s.attempts>1000000000)return;
    snprintf(saved,sizeof saved,"%s/%s.sav",stats_folder(),stage);
    stats_save(file,&s);
    t_stats check=stats_read(file);
    if(!FileExists(saved)||check.hash!=s.hash||check.best!=s.best||check.practice!=s.practice||check.attempts!=s.attempts)
        sync_failed=1;
}

static void fetch_comments(void)
{
    cJSON_Delete(comments);comments=NULL;
    send_request(COMMENTS,TextFormat("/comments/%d?page=%d",lid,comment_page),NULL,0);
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
    if(mode==SYNC_SAVE && (!ok || status!=200))clear_batch();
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
    if(mode==LEVEL_RANK){board_rows=r;return;}
    if(mode==COMMENTS){comments=r;return;}
    if(mode==WRITE_COMMENT){
        draft[0]=0;comment_page=0;cJSON_Delete(r);fetch_comments();return;
    }
    if(mode==SYNC_SAVE){
        int count=cJSON_GetArraySize(r);
        if(save_pos>=saves.count){
            for(int i=0;i<count && i<500;i++)merge_progress(cJSON_GetArrayItem(r,i));
            if(count>500)sync_page++;
        }
        cJSON_Delete(r);
        if(save_pos<saves.count || count>500){sync_batch();return;}
        clear_batch();load_bests();
        note(sync_failed?"Some saves could not sync":"Progress synced");
        if(!rows && tab==0)refresh();
        return;
    }
    if(mode==PROFILE){cJSON_Delete(profile);profile=r;return;}
    if(mode==FRIEND){cJSON_Delete(r);fetch_profile();return;}
    if(mode==SCORE){
        if(num(r,"score")>day_best)day_best=num(r,"score");
        snprintf(reward,sizeof reward,"+%d Flop Points",num(r,"earned"));
        cJSON_Delete(r);return;
    }
    if(mode==LIST){rows=r;load_bests();return;}
    if(mode==AUTH){
        snprintf(session,sizeof session,"%s",str(r,"token"));
        snprintf(account,sizeof account,"%s",str(r,"name"));
        mod=!strcmp(str(r,"role"),"admin")||!strcmp(str(r,"role"),"mod");
        tab=HOME;focus=page=filter=0;query[0]=0;
        if(return_publish && ready)tab=5;
        return_publish=0;
        stats_account(account);
        cJSON_Delete(rows);rows=NULL;
        cJSON_Delete(r);start_sync();return;
    }
    if(mode==POST_MAP){ready=0;tab=3;page=filter=0;query[0]=0;}
    cJSON_Delete(r);refresh();
}
void community_open(t_app *a){
    discussion=options=return_publish=0;draft[0]=0;
    a->screen=COMMUNITY;tab=HOME;page=filter=focus=0;query[0]=0;note("");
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
// Cache the same packet that the server replays. A percentage alone
// cannot prove that the current level was completed.
int replace_file(const char *from,const char *to);

static const char *prepare_map(const char *file,const t_lvl *l)
{
    const char *name=GetFileNameWithoutExt(file);
    ready=bytes=0;
    if(!name || !*name || strlen(name)>31 ||
       strspn(name,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=strlen(name))
        return "Use letters, numbers, - or _ in the level name";
    if(!l || !l->nb_obj || l->nb_obj>8000)
        return "Verification requires 1 to 8000 objects";
    if(find_startpos(l))return "Remove StartPos and save before verifying";
    snprintf(title,sizeof title,"%s",name);
    snprintf(path,sizeof path,"%s",file);
    bytes=read_map(snapshot);
    if(!bytes)return "Cannot read level or file exceeds 2 MB";
    if(bytes<24 || (snapshot[4]!=5 && snapshot[4]!=6 && snapshot[4]!=7 && snapshot[4]!=8)){
        bytes=0;
        return "Save this level again in the editor before verifying";
    }
    return NULL;
}

static int current_map(void)
{
    return bytes>0 && read_map(packet+4)==bytes && !memcmp(packet+4,snapshot,bytes);
}

static int pack_replay(void)
{
    if(length<1 || length>(int)sizeof keys || !current_map())return 0;
    for(int i=0;i<4;i++)packet[i]=(bytes>>(8*i))&255;
    memcpy(packet+4+bytes,keys,length);
    return 4+bytes+length;
}

static int save_replay(int size)
{
    char dst[96],tmp[112];
    MakeDirectory(SAVE_DIR);
    snprintf(dst,sizeof dst,SAVE_DIR "/verified_%s.run",title);
    snprintf(tmp,sizeof tmp,"%s.tmp",dst);
    FILE *f=fopen(tmp,"wb");
    if(!f)return 0;
    int ok=fwrite(packet,1,size,f)==(size_t)size;
    if(fclose(f)!=0)ok=0;
    if(ok && replace_file(tmp,dst)==0)return 1;
    remove(tmp);
    return 0;
}

static void restore_replay(void)
{
    ready=length=0;
    if(!bytes)return;
    FILE *f=fopen(TextFormat(SAVE_DIR "/verified_%s.run",title),"rb");
    if(!f)return;
    size_t n=fread(packet,1,sizeof packet,f);
    int ok=!ferror(f);
    fclose(f);
    if(!ok || n<=4u+bytes || n>4u+bytes+sizeof keys)return;
    for(int i=0;i<4;i++)if(packet[i]!=((bytes>>(8*i))&255))return;
    if(memcmp(packet+4,snapshot,bytes))return;
    for(size_t i=4u+bytes;i<n;i++)if(packet[i]>1)return;
    length=(int)n-4-bytes;
    memcpy(keys,packet+4+bytes,length);
    ready=1;
}

int custom_verified(const t_app *a)
{
    return a->back==SELECT && a->custom && ready && !strcmp(path,a->lvl_path);
}

void submit_score(t_app *a,int value){
    if(a->back!=COMMUNITY || !online_card || !*session || a->practice ||
       a->assisted || a->noclip || a->startpos || length<1 || length>(int)sizeof keys)return;
    time_t day=time(NULL)/86400;
    if(day!=best_day){best_day=day;day_best=0;}
    if(value<=day_best && value<100)return;
    if(req && mode==SCORE)release();
    send_request(SCORE,TextFormat("/finish/run/%d",vid),keys,length);
}

void community_finish(t_app *a){
    if(a->back==COMMUNITY){submit_score(a,100);return;}
    int custom=a->back==SELECT && a->custom;
    if(a->back==VERIFY || custom){
        ready=0;
        if(a->practice || a->assisted || a->noclip || a->startpos ||
           (custom && (custom_error || strcmp(path,a->lvl_path)))){
            note("Verification requires normal mode without StartPos");
            return;
        }
        int size=pack_replay();
        if(!size){note("Check the saved version and 10 minute limit");return;}
        ready=1;
        note(save_replay(size)?"Verified! Click Publish to send this version.":"Verified for this session only");
        return;
    }
    if(a->back!=VERIFY){
        if(!a->practice && !a->assisted && !a->startpos && *session && card_rating &&
           length>0 && length<=(int)sizeof keys){
            if(a->back==SELECT && !a->custom){
                char *name=curl_easy_escape(NULL,GetFileNameWithoutExt(a->lvl_path),0);
                if(name)send_request(SCORE,TextFormat("/finish/official/%s",name),keys,length);
                curl_free(name);
            }
        }
        return;
    }
}
static void publish(void){
    if(!*session){note("Log in first");return;}
    int size=ready?pack_replay():0;
    if(!size){ready=0;note("Level edited. Verify again.");return;}
    send_request(POST_MAP,TextFormat("/publish/%s",title),packet,size);
}

void custom_publish(t_app *a)
{
    if(!custom_verified(a))return;
    clear_checkpoints(a);
    a->screen=COMMUNITY;
    discussion=options=page=filter=focus=0;query[0]=0;
    if(*session){tab=5;publish();}
    else{
        tab=ACCOUNT;return_publish=1;
        cJSON_Delete(rows);rows=NULL;
        note("Log in, then click Publish to send your verified level.");
    }
}
static void panel(Rectangle r, Color fill)
{
    DrawRectangleRec(r,fill);
    DrawRectangleLinesEx(r,5,BLACK);
}

static void fit(const char *s,int x,int y,int w,int size,Color c)
{
    while(size>12 && text_width(s,size)>w)size--;
    BeginScissorMode(x,y,w,size+6);
    text_draw(s,x,y,size,c);
    EndScissorMode();
}
static int hot(Rectangle r){return CheckCollisionPointRec(GetMousePosition(),r);}
static int clicked(Rectangle r){return hot(r)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);}
static void community_bg(void)
{
    DrawRectangle(0,0,SCREEN_X,SCREEN_Y,DARK_BG);
}

static int btn(int x,int y,int w,const char *s,int active)
{
    return gd_button((Rectangle){x,y,w,42},s,23,active);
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
    DrawRectangleRec(box,BLACK);
    DrawRectangleLinesEx(box,3,focus==id?YELLOW_UI:LIGHTGRAY);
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
            t_lvl *l=load_lvl(file);
            const char *error=prepare_map(file,l);
            if(error){free_lvl(l);note(error);break;}
            free_lvl(a->lvl);a->lvl=l;note("");start_play(a,VERIFY);break;
        }
    }
    if(ready && btn(680,235,510,TextFormat("Publish   %s",title),1))publish();
    if(page && btn(300,580,135,"Previous",0))page--;
    if((int)files.count>(page+1)*6 && btn(460,580,135,"Next",0))page++;
    UnloadDirectoryFiles(files);
}
static void act(const char *op){
    send_request(ACTION,TextFormat("/action/%d/%s?rating=%d&quality=%d",vid,op,rate,quality),"",0);
}
static void open_comments(cJSON *r)
{
    lid=num(r,"id");
    discussion=1;comment_page=0;focus=0;draft[0]=0;
    fetch_comments();
}

static void comment_panel(void)
{
    cJSON *item=cJSON_GetArrayItem(rows,selected);
    fit(TextFormat("Comments   /   %s",str(item,"title")),58,97,902,32,YELLOW_UI);
    if(btn(1045,94,175,"Back",0)||IsKeyPressed(KEY_ESCAPE)){
        discussion=0;focus=0;note("");return;
    }
    int count=cJSON_GetArraySize(comments);
    if(!count)text_draw("No comments yet",485,298,28,YELLOW_UI);
    for(int i=0;i<5 && i<count;i++){
        cJSON *row=cJSON_GetArrayItem(comments,i);
        int y=154+77*i;
        panel((Rectangle){58,y,1160,68},YELLOW_UI);
        fit(str(row,"owner"),76,y+7,880,19,DARK_BG);
        fit(str(row,"body"),76,y+32,1000,21,BLACK);
        if((mod || !strcmp(str(row,"owner"),account)) && btn(1094,y+12,110,"Delete",0)){
            cJSON *body=cJSON_CreateObject();
            cJSON_AddNumberToObject(body,"delete",num(row,"id"));
            json_post(WRITE_COMMENT,TextFormat("/comments/%d",lid),body);return;
        }
    }
    if(*session){
        int c,bytes;
        while((c=GetCharPressed())>0){
            if(c<32 || c>255 || (c>=127 && c<161) || GetCodepointCount(draft)>=140)continue;
            const char *u=CodepointToUTF8(c,&bytes);
            size_t len=strlen(draft);
            memcpy(draft+len,u,bytes);draft[len+bytes]=0;
        }
        if((IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE)) && *draft){
            int n=(int)strlen(draft);
            do {n--;} while(n && (draft[n]&0xc0)==0x80);
            draft[n]=0;
        }
        panel((Rectangle){58,548,990,56},BLACK);
        const char *visible=draft;
        while(text_width(visible,21)>855){
            GetCodepointNext(visible,&bytes);visible+=bytes;
        }
        text_draw(*draft?visible:"Write a comment...",76,564,21,*draft?WHITE:LIGHTGRAY);
        text_draw(TextFormat("%d/140",GetCodepointCount(draft)),945,565,18,YELLOW_UI);
        if((btn(1066,555,152,"Post",1)||IsKeyPressed(KEY_ENTER)) && *draft){
            cJSON *body=cJSON_CreateObject();
            cJSON_AddStringToObject(body,"text",draft);
            json_post(WRITE_COMMENT,TextFormat("/comments/%d",lid),body);return;
        }
    }else text_draw("Log in to comment",58,557,24,WHITE);
    fit(msg,58,642,740,19,YELLOW_UI);
    if(comment_page && btn(830,635,150,"Newer",0)){comment_page--;fetch_comments();}
    if(count>5 && btn(1068,635,150,"Older",0)){comment_page++;fetch_comments();}
}

static void fetch_board(int category,int page_num){
    const char *tabs[]={"global","friends","daily"};
    board_open=1;board_tab=category;board_page=page_num;
    cJSON_Delete(board_rows);board_rows=NULL;
    send_request(LEVEL_RANK,TextFormat("/board/%d?tab=%s&page=%d",vid,tabs[category],page_num),NULL,0);
}
static void level_ranks(void){
    const char *labels[]={"Global","Friends","Daily (UTC)"};
    cJSON *row=cJSON_GetArrayItem(rows,selected);
    panel((Rectangle){172,73,936,604},DARK_BG);
    fit(TextFormat("%s    /    v%d",str(row,"title"),num(row,"rev")),220,96,810,33,YELLOW_UI);
    for(int i=0;i<3;i++)
        if(btn(217+287*i,153,269,labels[i],board_tab==i)){
            if(i==1 && !*session){note("Log in for friends");return;}
            fetch_board(i,0);return;
        }
    if(*msg)fit(msg,220,207,800,19,ORANGE);
    int total=cJSON_GetArraySize(board_rows);
    if(!total && !*msg)text_draw("No verified attempts yet",420,352,28,WHITE);
    for(int i=0;i<8 && i<total;i++){
        cJSON *entry=cJSON_GetArrayItem(board_rows,i);
        int score=num(entry,"score"),y=242+i*43;
        Color color=!strcmp(account,str(entry,"name"))?YELLOW_UI:WHITE;
        text_draw(TextFormat("#%d",board_page*8+i+1),232,y,22,color);
        text_draw(str(entry,"name"),343,y,22,color);
        DrawRectangle(730,y+8,190,10,GRAY);
        DrawRectangle(730,y+8,190*score/100,10,score==100?LIME:SKYBLUE);
        text_draw(TextFormat("%d%%",score),958,y,22,color);
    }
    if(btn(217,607,238,"Back",0)||IsKeyPressed(KEY_ESCAPE)){
        board_open=0;options=1;note("");return;
    }
    if(board_page && btn(534,607,233,"Previous",0))fetch_board(board_tab,board_page-1);
    if(total>8 && btn(817,607,238,"Next",0))fetch_board(board_tab,board_page+1);
}
static void details(void){
    cJSON *r=cJSON_GetArrayItem(rows,selected);
    if(!r)return;
    vid=num(r,"vid");
    panel((Rectangle){830,205,398,tab==4?417:246},BLACK);
    text_draw(TextFormat("#%d   v%d   by %s",num(r,"id"),num(r,"rev"),str(r,"owner")),848,222,17,WHITE);
    text_draw(TextFormat("%s   +%d   /   -%d",str(r,"state"),num(r,"likes"),num(r,"dislikes")),848,253,20,YELLOW_UI);
    if(!num(r,"hidden")){
        if(btn(847,290,172,"Play",1))send_request(PLAY_MAP,TextFormat("/play/%d",vid),NULL,0);
        if(btn(1030,290,176,"Download",0))send_request(DOWNLOAD,TextFormat("/play/%d",vid),NULL,0);
        if(btn(370,565,250,"Leaderboard",0)){fetch_board(0,0);return;}
        if(btn(370,515,250,"Comments",1)){open_comments(r);return;}
        if(*session && btn(847,340,104,"Like",0))act("like");
        if(*session && btn(958,340,125,"Dislike",0))act("dislike");
        if(*session && btn(1090,340,116,"Report",0))act("report");
    }
    if(btn(847,351+35,359,"Creator profile",0)){show_profile(str(r,"owner"));return;}
    if(num(r,"quality"))
        text_draw(TextFormat("Quality  %d / 5",num(r,"quality")),80,394,25,YELLOW_UI);
    if(!mod || tab!=4){
        fit(TextFormat("Difficulty   %d / 10      |      %d seconds",num(r,"rating"),
            (num(r,"ticks")+PHYSICS_HZ-1)/PHYSICS_HZ),80,447,648,22,YELLOW_UI);
        return;
    }
    text_draw(TextFormat("Quality   %d / 5",quality),80,451,25,WHITE);
    if(btn(293,442,56,"-",0) && quality>1)quality--;
    if(btn(362,442,56,"+",0) && quality<5)quality++;
    text_draw(TextFormat("+%d Creator Points",quality>3?quality-2:1),450,451,23,YELLOW_UI);
    text_draw(TextFormat("Difficulty %d/10     Reports %d",rate,num(r,"reports")),848,431,17,WHITE);
    if(btn(847,455,60,"-",0)&&rate>1)rate--;
    if(btn(915,455,60,"+",0)&&rate<10)rate++;
    if(btn(986,455,220,"Approve",1))act("approve");
    if(btn(847,508,172,"Reject",0))act("reject");
    if(btn(1030,508,176,num(r,"hidden")?"Restore":"Hide",0))act(num(r,"hidden")?"restore":"hide");
    if(btn(847,561,359,"Clear reports",0))act("clear");
}
static void profile_panel(void);
static Color difficulty_color(int n)
{
    return !n?LIGHTGRAY:n<=3?YELLOW_UI:n<=6?YELLOW_HOVER:ORANGE;
}

// Each badge uses the player's own sprite and a colour keyed to difficulty.
static void tile(t_app *a,cJSON *r,int i)
{
    int x=44+(i%2)*606,y=222+(i/2)*136,d=num(r,"rating");
    Rectangle box={x,y,586,117},more={x+519,y+7,54,34};
    Color accent=difficulty_color(d);
    int hover=hot(box)&&!hot(more);
    panel(box,hover?YELLOW_HOVER:YELLOW_UI);
    DrawRectangle(x+9,y+9,90,99,accent);
    Texture2D t=a->assets.player;
    DrawTexturePro(t,(Rectangle){0,0,t.width,t.height},(Rectangle){x+54,y+41,49,49},
                   (Vector2){24,24},hover?9:-9,WHITE);
    const char *rank=num(r,"hidden")?"Hidden":d?TextFormat("%d/10",d):"Unrated";
    text_draw(rank,x+54-text_width(rank,18)/2,y+77,18,BLACK);
    fit(str(r,"title"),x+115,y+8,394,29,BLACK);
    fit(TextFormat("by %s",str(r,"owner")),x+116,y+45,277,19,DARK_BG);
    int duration=(num(r,"ticks")+PHYSICS_HZ-1)/PHYSICS_HZ;
    text_draw(TextFormat("%d:%02d",duration/60,duration%60),x+405,y+46,17,BLACK);
    text_draw(TextFormat("+%d / -%d",num(r,"likes"),num(r,"dislikes")),x+470,y+46,16,BLACK);
    DrawRectangle(x+115,y+84,367,12,YELLOW_HOVER);
    if(bests[i])DrawRectangle(x+115,y+84,367*bests[i]/100,12,BLACK);
    text_draw(TextFormat("%d%%",bests[i]),x+496,y+76,21,BLACK);
    DrawRectangleRec(more,hot(more)?ORANGE:YELLOW_HOVER);
    for(int k=-1;k<=1;k++)DrawCircle(x+546+11*k,y+24,3,BLACK);
    if(clicked(box)){
        selected=i;rate=d?d:5;quality=num(r,"quality")?num(r,"quality"):3;vid=num(r,"vid");
        if(tab==4||hot(more)||num(r,"hidden"))options=1;
        else send_request(PLAY_MAP,TextFormat("/play/%d",vid),NULL,0);
    }
}

static void rankings(void)
{
    if(btn(44,157,235,"Flop Points",!creator_board)){
        creator_board=0;page=0;refresh();return;
    }
    if(btn(294,157,235,"Creator Points",creator_board)){
        creator_board=1;page=0;refresh();return;
    }
    text_draw("Flop Points",768,165,21,creator_board?WHITE:YELLOW_UI);
    text_draw("Creator Points",1010,165,21,creator_board?YELLOW_UI:WHITE);
    int count=cJSON_GetArraySize(rows);
    if(!count)text_draw("No players yet",520,360,29,YELLOW_UI);
    for(int i=0;i<6 && i<count;i++){
        cJSON *row=cJSON_GetArrayItem(rows,i);
        int y=217+i*70,rank=page*6+i+1;
        Rectangle r={44,y,1190,57};
        panel(r,hot(r)?YELLOW_HOVER:YELLOW_UI);
        DrawRectangle(54,y+6,108,45,rank==1?ORANGE:BLACK);
        text_draw(TextFormat("#%d",rank),70,y+13,23,rank==1?BLACK:WHITE);
        fit(str(row,"name"),188,y+11,520,27,BLACK);
        text_draw(TextFormat("%d",num(row,"fp")),803,y+11,26,creator_board?BLACK:DARK_BG);
        text_draw(TextFormat("%d",num(row,"cp")),1062,y+11,26,creator_board?DARK_BG:BLACK);
        if(clicked(r)){show_profile(str(row,"name"));return;}
    }
    if(page && btn(858,650,128,"Previous",0)){page--;refresh();return;}
    text_draw(TextFormat("Page %d",page+1),1006,660,22,WHITE);
    if(count>6 && btn(1115,650,121,"Next",0)){page++;refresh();}
}

static void navigate(int dest)
{
    board_open=page=filter=focus=options=discussion=0;
    selected=-1;query[0]=0;note("");
    if(dest==8){
        tab=8;parent_tab=HOME;
        if(*account){show_profile(account);return;}
        cJSON_Delete(profile);profile=NULL;person[0]=search_name[0]=0;
    }
    tab=dest;
    if(tab<=4 || tab==7 || tab==9 || tab==10)refresh();
}

static const char *section(void)
{
    switch(tab){
        case 3: case 5: case 6:return "My levels";
        case 7: case 8: case 9:return "Players";
        case 4:return "Moderation";
        case 10:return "Rankings";
        case ACCOUNT:return "Account";
        default:return "Explore";
    }
}

static void home_panel(t_app *a)
{
    const char *names[]={"Explore","My levels","Players","Rankings","Moderation"};
    int target[]={0,*session?3:6,8,10,4};
    int width=text_width("COMMUNITY",60);
    text_draw("COMMUNITY",(SCREEN_X-width)/2,70,60,YELLOW_UI);
    draw_dancing_two((SCREEN_X+width)/2+30,105);
    draw_splash((SCREEN_X+width)/2+60,175);
    for(int i=0;i<4+mod;i++){
        if(gd_button((Rectangle){490,220+i*98,300,70},names[i],40,0)){
            navigate(target[i]);return;
        }
    }
    if(gd_button((Rectangle){962,24,278,60},*session?"My account":"Log in / Register",29,0)){
        navigate(ACCOUNT);return;
    }
    if(*account)fit(account,968,92,265,23,WHITE);
    fit(msg,44,553,403,20,YELLOW_UI);
    if(button(a,BTN_BACK,(Rectangle){40,630,200,60},"BACK") || IsKeyPressed(KEY_ESCAPE))
        a->screen=MENU;
}

static void account_panel(t_app *a)
{
    panel((Rectangle){270,152,740,410},BLACK);
    if(!*session){
        text_draw("Log in or create an account",315,182,32,YELLOW_UI);
        field(315,258,648,1,login,24,"Username");
        field(315,321,648,2,password,96,"Password (10+)");
        if(btn(315,408,310,"Log in",1)||IsKeyPressed(KEY_ENTER)){auth("login");return;}
        if(btn(651,408,312,"Register",0))auth("register");
        text_draw("Your records sync when you log in.",315,489,21,WHITE);
        return;
    }
    fit(account,315,181,635,35,YELLOW_UI);
    if(btn(315,252,304,"My profile",0)){navigate(8);return;}
    if(btn(643,252,320,"Log out",0)){
        stats_account(NULL);account[0]=session[0]=0;mod=ready=0;
        cJSON_Delete(profile);profile=NULL;
        cJSON_Delete(rows);rows=NULL;
        community_open(a);return;
    }
    text_draw("Progress",315,336,27,YELLOW_UI);
    text_draw("Import local adds guest records from this device.",315,380,21,WHITE);
    if(btn(315,447,304,"Sync progress",1)){start_sync();return;}
    if(btn(643,447,320,"Import local",0)){
        clear_batch();sync_page=sync_failed=0;
        saves=LoadDirectoryFilesEx(SAVE_DIR,".sav",false);
        sync_batch();
    }
}

static int section_tabs(void)
{
    static const int explore[]={0,2,1},library[]={3,5,6},people[]={8,7};
    const int *items=explore;
    int count=3;
    if(tab==3||tab==5||tab==6)items=library;
    else if(tab==8||tab==7||tab==9){items=people;count=2;}
    else if(tab==4||tab==10){
        text_draw(tab==4?"Reports and level review":"Player rankings",44,95,28,YELLOW_UI);
        return 0;
    }
    for(int j=0;j<count;j++){
        int id=items[j];
        int locked=!*session && (id==3||id==5||id==7);
        const char *name=locked?TextFormat("%s   /   Log in",labels[id]):labels[id];
        if(btn(44+252*j,92,238,name,tab==id)){
            navigate(locked?ACCOUNT:id);return 1;
        }
    }
    return 0;
}

void community_screen(t_app *a){
    poll_request(a);
    if(a->screen!=COMMUNITY)return;
    community_bg();
    if(tab==HOME && !req){home_panel(a);return;}
    text_draw("Community",39,16,36,YELLOW_UI);
    if(req){
        text_draw(msg,320,25,22,WHITE);
        if(mode!=SCORE && (IsKeyPressed(KEY_ESCAPE)||btn(1070,15,160,"Cancel",0))){
            release();clear_batch();navigate(HOME);
        }
        return;
    }
    if(board_open){level_ranks();return;}
    if(discussion){comment_panel();return;}
    if(options){
        cJSON *r=cJSON_GetArrayItem(rows,selected);
        DrawRectangle(0,76,1280,644,Fade(BLACK,.66));
        panel((Rectangle){40,204,750,418},DARK_BG);
        fit(str(r,"title"),80,272,660,46,YELLOW_UI);
        fit(TextFormat("by %s",str(r,"owner")),80,342,650,32,WHITE);
        if(btn(80,515,250,"Back to levels",0)||IsKeyPressed(KEY_ESCAPE)){options=0;return;}
        details();
        if(req || tab==8)options=0;
        return;
    }
    if(tab!=HOME)text_draw(TextFormat("/   %s",section()),287,23,26,WHITE);
    if(tab!=ACCOUNT && btn(958,15,276,*account?"My account":"Log in / Register",0)){
        navigate(ACCOUNT);return;
    }
    if(btn(44,650,135,"Back",0)||IsKeyPressed(KEY_ESCAPE)){
        if(tab==9){show_profile(creator);return;}
        if(tab==8 && parent_tab!=HOME){
            tab=parent_tab;page=parent_page;filter=parent_filter;focus=0;
            snprintf(query,sizeof query,"%s",parent_query);
            parent_tab=HOME;note("");refresh();return;
        }
        memset(password,0,sizeof password);
        return_publish=0;navigate(HOME);
        return;
    }
    fit(msg,202,662,630,19,YELLOW_UI);

    if(tab==ACCOUNT){account_panel(a);return;}
    if(section_tabs())return;
    if(tab==10){rankings();return;}
    if(tab==8){profile_panel();return;}
    if(tab==6){offline(a);return;}
    if(tab==5){local(a);return;}
    field(44,155,417,3,query,31,"Find a level, creator or ID");
    if(btn(475,155,132,"Search",1)||(focus==3&&IsKeyPressed(KEY_ENTER))){page=0;refresh();return;}
    if(btn(623,155,218,filter?TextFormat("Difficulty %d/10",filter):"All difficulties",0)){
        filter=(filter+1)%11;page=0;refresh();return;
    }
    if(tab==9 && btn(857,155,245,creator,1)){show_profile(creator);return;}
    if(btn(1115,155,121,"Refresh",0)){refresh();return;}
    int n=cJSON_GetArraySize(rows);
    if(!n)text_draw(tab==7?"No recent levels from friends.":"No levels found.",434,371,28,YELLOW_UI);
    for(int i=0;i<6&&i<n;i++){
        tile(a,cJSON_GetArrayItem(rows,i),i);
        if(req||options)return;
    }
    if(page && btn(858,650,128,"Previous",0)){page--;refresh();return;}
    text_draw(TextFormat("Page %d",page+1),1006,660,22,WHITE);
    if(n>6 && btn(1115,650,121,"Next",0)){page++;refresh();return;}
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
    if(!profile){
        if(!*session){
            text_draw("Find a player by username",360,320,34,YELLOW_UI);
            if(btn(434,394,412,"Log in to manage friends",1))navigate(ACCOUNT);
        }
        return;
    }
    panel((Rectangle){50,222,548,358},BLACK);
    fit(person,78,246,480,33,YELLOW_UI);
    text_draw(TextFormat("%d   Flop Points",num(profile,"fp")),78,315,30,WHITE);
    text_draw(TextFormat("%d   Creator Points",num(profile,"cp")),78,365,30,RAYWHITE);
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
    online_card=online;day_best=0;
    if(back==SELECT && a->custom){
        custom_error=prepare_map(a->lvl_path,a->lvl);
        if(!custom_error)restore_replay();
    }
    card_best=stats_load(a->lvl_path,a->lvl).best;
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
    community_bg();
    panel((Rectangle){209,67,862,576},DARK_BG);
    const char *name=r?str(r,"title"):GetFileNameWithoutExt(a->lvl_path);
    int size=48;
    while(size>14 && text_width(name,size)>790)size--;
    centered(name,98,size,YELLOW_UI);
    if(r && btn(430,169,420,TextFormat("By %s",str(r,"owner")),0)){
        a->screen=COMMUNITY;show_profile(str(r,"owner"));return;
    }
    if(!r)centered(a->back==COMMUNITY?"Offline":a->custom?"Custom":"Official",176,26,RAYWHITE);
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
    if(a->back==SELECT && a->custom){
        const char *hint=custom_error?custom_error:custom_verified(a)?"Verified replay saved":
            a->noclip?"Noclip cannot verify a level":"Finish in normal mode to verify this saved version";
        centered(hint,442,21,custom_error?ORANGE:custom_verified(a)?YELLOW_UI:RAYWHITE);
        if(!custom_error && btn(470,589,294,custom_verified(a)?(*session?"Publish":"Log in to publish"):"Verify",1)){
            if(custom_verified(a))custom_publish(a);
            else {a->noclip=0;start_play(a,SELECT);}
            return;
        }
    }
    else centered(a->noclip?"Training only   /   No records or points":!card_rating?"No points for this level":
        *session?"First verified clear only":"Log in before playing to earn points",442,21,RAYWHITE);
    centered(TextFormat("Best   %d%%",card_best),480,22,YELLOW_UI);
    if(r && btn(784,589,230,"Leaderboard",0)){a->screen=COMMUNITY;fetch_board(0,0);return;}
    if(r && btn(470,589,294,"Comments",0)){
        a->screen=COMMUNITY;open_comments(r);return;
    }
    if(btn(265,522,185,"Back",0)||IsKeyPressed(KEY_ESCAPE)){a->screen=a->back;return;}
    if(btn(470,522,294,a->noclip?"Noclip ON":"Noclip OFF",a->noclip))a->noclip=!a->noclip;
    if(gd_button((Rectangle){784,508,230,72},"PLAY",34,1))start_play(a,a->back);
}
