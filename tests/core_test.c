/* Native unit tests for the production provider. No game or save files.
 * The fake host presents the ABI 17 prefix even with ABI 18 headers. */
#include <assert.h>
#include <stdlib.h>
#include "../src/core.c"

_Static_assert(sizeof(SbRequest)==32 && sizeof(SbSnapshot)==40 && sizeof(SbRules)==16,
               "Review the public v1 layout before changing a consumer");
#ifdef RM_NATIVE_ABI_V17_SIZE
_Static_assert(RM_NATIVE_ABI_V17_SIZE==992,"Unexpected ABI 17 prefix");
#endif

typedef struct { int len; unsigned char data[64]; } File;
static File files[3][2];
static unsigned probes,reads,frees,attempts,writes;
static int reject_registration,fail_read,fail_write;
static RmActionFn editor,draw;
static RmHostApi api;
static const char *click;
static unsigned clicks;

/* Only these six files can exist. Unexpected paths fail the test. */
static File *find_file(const RmHostApi *a,const char *path){
    assert(a==&api);
    for(int i=0;i<3;i++)for(int j=0;j<2;j++){
        char name[48];
        snprintf(name,sizeof name,"save_0/sunbreak_%d_%c.bin",i,'a'+j);
        if(!strcmp(path,name))return &files[i][j];
    }
    abort();
}
static int exists(const RmHostApi *a,const char *path){
    probes++;
    return find_file(a,path)->len>0;
}
static int read_file(const RmHostApi *a,const char *path,void **out,int *n,int max){
    File *f=find_file(a,path);
    assert(f->len>0 && f->len<=max);
    if(fail_read)return -1;
    *out=malloc((size_t)f->len);
    assert(*out);
    *n=f->len;
    memcpy(*out,f->data,(size_t)f->len);
    reads++;
    return 0;
}
static void release(void *p){assert(p);frees++;free(p);}
static int write_file(const RmHostApi *a,const char *path,const void *data,int len){
    File *f=find_file(a,path);
    assert(len==32);
    attempts++;
    if(fail_write)return -1;
    memcpy(f->data,data,(size_t)len);
    f->len=len;
    writes++;
    return 0;
}
static int action(const RmHostApi *a,const char *id,const char *where,
                  const char *label,const char *help,RmActionFn fn,void *user){
    assert(a==&api && !strcmp(id,"sunbreak_rules") && !strcmp(where,"mods"));
    assert(*label && *help && fn && !user);
    if(reject_registration)return -1;
    editor=fn;
    return 1;
}
static int add_page(const RmHostApi *a,const char *title,RmActionFn fn,void *user,int *handle){
    assert(a==&api && *title && fn && !user);
    draw=fn;
    *handle=1;
    return 0;
}
static void log_line(const RmHostApi *a,int level,const char *s){assert(a==&api && level>0 && *s);}
static void text_line(const RmHostApi *a,const char *s){assert(a==&api && *s);}
static int button(const RmHostApi *a,const char *s){
    assert(a==&api && *s);
    if(!click || !strstr(s,click))return 0;
    clicks++;
    return 1;
}
static int checkbox(const RmHostApi *a,const char *s,int v){text_line(a,s);return v;}
static int dropdown(const RmHostApi *a,const char *s,const char *options,int v){
    text_line(a,s);
    assert(v>=0 && v<=3 && *options);
    return v;
}
static RmHostApi api={
    .version=17,.size=992,.setting_action=action,.log=log_line,
    .save_exists=exists,.save_read=read_file,.save_write=write_file,.asset_free=release,
    .ui_page_add=add_page,.ui_text=text_line,.ui_button=button,.ui_checkbox=checkbox,.ui_select=dropdown,
};
static void launch(void){
    rmod_shutdown();
    assert(reads==frees && !rmod_query_interface(SB_RULES,SB_ABI));
    probes=reads=frees=attempts=writes=clicks=0;
    editor=draw=NULL;
    assert(!rmod_init(&api) && editor && !draw);
    assert(!current && !probes && !reads && !attempts);
}
static void press(const char *label,int available){
    if(!draw)editor(&api,NULL);
    assert(draw);
    click=label;
    unsigned before=clicks;
    draw(&api,NULL);
    assert(clicks==before+(unsigned)available);
    click=NULL;
}
static const SbRules *service(void){
    const SbRules *s=(const SbRules *)rmod_query_interface(SB_RULES,SB_ABI);
    assert(s && s->header.abi==1 && s->header.size==sizeof *s && s->resolve);
    return s;
}
static SbRequest request(unsigned slot,unsigned phase){
    return (SbRequest){sizeof(SbRequest),slot,SB_DB,phase,SB_EQUIPPED|SB_GUILD,SB_DB_MASK,"rise-db"};
}
static SbSnapshot query(unsigned slot,unsigned phase,unsigned mode){
    SbRequest in=request(slot,phase);
    SbSnapshot out={.size=sizeof out};
    assert(!service()->resolve(&in,&out));
    assert(out.size==sizeof out && out.slot==slot && out.weapon==SB_DB && out.mode==mode);
    assert(out.valid==(mode==SB_LOADOUT?SB_DB_MASK:0));
    assert((out.departure!=0)==(phase!=SB_TOWN));
    return out;
}
static void abi_and_validation(void){
    assert(!rmod_query_interface(SB_RULES,SB_ABI) && rmod_init(NULL)<0);
    api.version=18;api.size=sizeof api;
    assert(rmod_init(&api)<0);
    api.version=17;api.size=991;
    assert(rmod_init(&api)<0);
    api.size=992;reject_registration=1;
    assert(rmod_init(&api)<0 && !rmod_query_interface(SB_RULES,SB_ABI));
    reject_registration=0;
    launch();
    assert(!rmod_query_interface(NULL,1) && !rmod_query_interface("other",1));
    assert(!rmod_query_interface(SB_RULES,2));
    const SbRules *s=service();
    SbRequest in=request(0,SB_TOWN);
    SbSnapshot out={.size=sizeof out-1};
    assert(s->resolve(&in,&out)<0 && s->resolve(NULL,&out)<0 && s->resolve(&in,NULL)<0);
    out.size=sizeof out;
    SbRequest bad[]={in,in,in,in,in,in,in,in};
    bad[0].size--; bad[1].slot=3; bad[2].weapon=7; bad[3].phase=SB_REPORT+1;
    bad[4].module=NULL; bad[5].module="rise-ls"; bad[6].supported^=1; bad[7].phase=SB_REPORT;
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++)assert(s->resolve(bad+i,&out)<0);
    press("Classic",0);
    assert(!current && !probes && !attempts);
    printf("PASS SDK v%d, ABI 17 / 992 B, registration and invalid requests\n",RM_NATIVE_API_VERSION);
}
static void profiles(void){
    SbSnapshot out=query(0,SB_TOWN,SB_LOCAL);
    assert(!out.revision && probes==2 && !reads && !writes);
    query(0,SB_TOWN,SB_LOCAL);
    assert(probes==2 && !hunters[1].loaded && !hunters[2].loaded);
    press("Sunbreak",1);
    out=query(0,SB_TOWN,SB_LOADOUT);
    const uint8_t initial[SB_LEVELS]={0,0,2,0,0,0,0,0,3,2};
    assert(out.revision==1 && !memcmp(out.level,initial,sizeof initial));
    assert(files[0][0].len==32 && !files[0][1].len);
    current->edit.level[SB_BURST]=3;
    press("Discard",1);
    assert(current->edit.level[SB_BURST]==2 && writes==1);
    Hunter *first=current;
    query(1,SB_TOWN,SB_LOCAL);
    assert(apply(first,first->profile)<0 && writes==1);
    press("Classic",1);
    query(1,SB_TOWN,SB_GU);
    query(2,SB_TOWN,SB_LOCAL);
    current->edit.source=0;
    press("Apply custom",1);
    query(2,SB_TOWN,SB_STYLE);
    current->edit.style=0;
    press("Apply custom",1);
    query(2,SB_TOWN,SB_GU);
    assert(writes==4 && probes==6);
    launch();
    assert(query(2,SB_TOWN,SB_GU).revision==2 && probes==2 && reads==2);
    assert(query(1,SB_TOWN,SB_GU).revision==1);
    assert(query(0,SB_TOWN,SB_LOADOUT).revision==1);
    assert(probes==6 && reads==4 && frees==4 && !attempts);
    puts("PASS lazy initialization, independent defaults, three hunters, edits, presets and restart");
}
static void departures(void){
    editor(&api,NULL);
    memset(current->edit.level,0,sizeof current->edit.level);
    press("Apply custom",1);
    SbSnapshot first=query(0,SB_DEPART,SB_LOADOUT);
    uint8_t zero[SB_LEVELS]={0};
    assert(first.valid==0x3ff && !memcmp(first.level,zero,sizeof zero));
    assert(current->in_quest && first.revision==2 && writes==1);
    press("Classic",0);
    assert(apply(current,current->profile)<0);
    SbRequest report=request(1,SB_REPORT);
    SbSnapshot out={.size=sizeof out};
    assert(service()->resolve(&report,&out)<0);
    report.slot=0;report.flags|=SB_OWNS;
    assert(!service()->resolve(&report,&out) && current->flags==report.flags);
    assert(out.departure==first.departure && out.revision==first.revision);
    out.level[SB_BURST]=3;
    out=query(0,SB_DEPART,SB_LOADOUT);
    assert(out.departure==first.departure && !out.level[SB_BURST] && attempts==1);
    query(0,SB_TOWN,SB_LOADOUT);
    assert(!current->in_quest && service()->resolve(&report,&out)<0);
    SbSnapshot second=query(0,SB_DEPART,SB_LOADOUT);
    assert(second.departure!=first.departure && second.revision==first.revision);
    query(0,SB_TOWN,SB_LOADOUT);
    press("Standalone",1);
    assert(query(0,SB_TOWN,SB_LOCAL).revision==3);
    assert(!memcmp(current->profile.level,zero,sizeof zero));
    puts("PASS explicit zero levels, immutable departure, owner report, return, next quest and release");
}
static void recovery(void){
    /* Slot 0 has a newer A (revision 3) and a valid older B (revision 2). */
    File good=files[0][0];
    for(int variant=0;variant<3;variant++){
        File bad=good;
        if(variant==0)bad.len=11;
        if(variant==1)bad.data[31]^=1;
        if(variant==2){
            Profile p;memcpy(&p,bad.data,sizeof p);
            p.level[SB_REDIRECTION]=1;
            p.check=checksum(&p);memcpy(bad.data,&p,sizeof p);
        }
        files[0][0]=bad;
        launch();
        assert(query(0,SB_TOWN,SB_LOADOUT).revision==2);
        assert(current->recovered && !current->readonly && !attempts);
        assert(!memcmp(&bad,&files[0][0],sizeof bad));
    }
    press("Classic",1);
    assert(query(0,SB_TOWN,SB_GU).revision==3 && writes==1);
    for(int variant=0;variant<4;variant++){
        File bad=good;
        if(variant==0)bad.data[3]='2';
        if(variant==1)bad.len++;
        if(variant==2)bad.data[8]=2;
        fail_read=variant==3;
        files[0][0]=bad;
        launch();
        query(0,SB_TOWN,SB_LOCAL);
        assert(current->readonly && !attempts);
        press("Sunbreak",0);
        assert(apply(current,current->profile)<0 && !attempts);
        assert(!memcmp(&bad,&files[0][0],sizeof bad));
    }
    fail_read=0;files[0][0]=good;
    puts("PASS torn, corrupt and invalid records, future version, long record, foreign slot and failed read");
}
static void failed_edits(void){
    launch();
    query(0,SB_TOWN,SB_LOCAL);
    Profile p=current->profile;
    File before[2];memcpy(before,files[0],sizeof before);
    Profile bad[]={p,p,p,p,p,p,p,p,p};
    bad[0].slot++;bad[1].serial--;bad[2].preset=4;bad[3].style=2;bad[4].source=2;
    bad[5].level[SB_HELLION]=2;bad[6].level[SB_BERSERK]=3;
    bad[7].level[SB_REDIRECTION]=1;bad[8].level[SB_WIND]=4;
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++)assert(apply(current,bad[i])<0);
    assert(!attempts);
    fail_write=1;press("Sunbreak",1);
    assert(attempts==1 && !writes && !memcmp(before,files[0],sizeof before));
    assert(!memcmp(&p,&current->profile,sizeof p));
    fail_write=0;press("Sunbreak",1);
    assert(query(0,SB_TOWN,SB_LOADOUT).revision==4 && writes==1 && attempts==2);
    current->profile.serial=UINT32_MAX;
    assert(apply(current,current->profile)<0 && attempts==2);
    puts("PASS stale, foreign and invalid edits, write failure, retry and serial overflow");
}
int main(void){
    abi_and_validation();
    profiles();
    departures();
    recovery();
    failed_edits();
    rmod_shutdown();
    assert(!rmod_query_interface(SB_RULES,SB_ABI) && !current && !sequence && !panel && reads==frees);
    return 0;
}
