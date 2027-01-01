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

typedef struct { int len; unsigned char data[512]; } File;
static File files[3][2],legacy[3][2];
static unsigned probes,reads,frees,attempts,writes;
static int reject_registration,fail_read,fail_write;
static RmActionFn editor,draw;
static RmHostApi api;
/* Only this module’s records are readable. */
static File *find_file(const RmHostApi *a,const char *path){
    assert(a==&api);
    for(int i=0;i<3;i++)for(int j=0;j<2;j++){
        char name[48];
        snprintf(name,sizeof name,"save_0/sunbreak_%d_%c.bin",i,'a'+j);
        if(!strcmp(path,name))return &legacy[i][j];
        box_path(name,i,j);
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
    assert(!strncmp(path,"box_",4) && len==sizeof(Profile));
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
static void logger(const RmHostApi *a,int level,const char *s){assert(a==&api && level>0 && *s);}
static void text_line(const RmHostApi *a,const char *s){assert(a==&api && *s);}
static RmHostApi api={
    .version=17,.size=992,.setting_action=action,.log=logger,
    .save_exists=exists,.save_read=read_file,.asset_free=release,
    .data_exists=exists,.data_read=read_file,.data_write=write_file,
    .ui_page_add=add_page,.ui_text=text_line,
};
static void launch(void){
    rmod_shutdown();
    assert(reads==frees && !rmod_query_interface(SB_RULES,SB_ABI));
    probes=reads=frees=attempts=writes=0;
    editor=draw=NULL;
    assert(!rmod_init(&api) && editor && !draw);
    assert(!current && !probes && !reads && !attempts);
    /* No in-game HUD in this fake host. An unsupported host must fall back. */
    assert(!native_ready && !rmod_query_interface(SB_RULES,SB_ABI));
    native_ready=1;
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
    editor(&api,NULL);assert(draw);draw(&api,NULL);
    assert(!current && !probes && !attempts);
    printf("PASS SDK v%d, ABI 17 / 992 B, registration and invalid requests\n",RM_NATIVE_API_VERSION);
}
static Hunter *fresh(unsigned slot){
    memset(files,0,sizeof files);
    memset(legacy,0,sizeof legacy);
    fail_write=fail_read=0;
    launch();
    query(slot,SB_TOWN,SB_LOCAL);
    assert(current && !attempts);
    return current;
}
static unsigned words,figures;
static void bounds(float x,float y){
    assert(x>=-8&&x<=1930&&y>=-8&&y<=1090);
}
static void rect(float x,float y,float r,float b,Ink ink,float corner){
    assert(ink&&r>=x&&b>=y&&corner==0);
    bounds(x,y);bounds(r,b);figures++;
}
static void circle(float x,float y,float r,Ink ink){
    assert(r>0&&ink);bounds(x,y);figures++;
}
static void triangle(float x,float y,float x1,float y1,float x2,float y2,Ink ink){
    assert(ink);bounds(x,y);bounds(x1,y1);bounds(x2,y2);figures++;
}
static void text(float x,float y,float px,Ink ink,const char *label){
    assert(px>0&&px<=48&&ink&&*label);
    bounds(x,y);
    for(const uint8_t *p=(const uint8_t *)label;*p;){
        assert(*p>=32);
        if(*p<128){p++;continue;}
        assert(*p>=194&&*p<=244);
        unsigned count=*p<224?1:*p<240?2:3;
        p++;
        while(count--)assert((*p++&192)==128);
    }
    words++;
}
static void measure(float px,const char *label,float *w,float *h){
    *h=px;*w=0;
    for(const uint8_t *p=(const uint8_t *)label;*p;p++)
        *w+=*p<128?px*.57f:*p>=192?px:0;
}
static const RmHudFrame frame={
    .size=sizeof(RmHudFrame),.version=RM_HUD_VERSION,.width=1920,.height=1080,
    .rect=rect,.circle=circle,.triangle=triangle,.text=text,.measure=measure
};
static void paint(BoxMenu *m){
    assert(current&&m->count&&index_of(m)<m->count&&m->depth<STACK);
    Facility screen={.open=1,.connected=current->connected,.profile=current->profile,
        .flags=current->flags,.sandbox=current->sandbox,.menu=*m,.scrolls=current->scrolls,
        .basic={"Hunter",202,100,100}};
    unsigned n=words,f=figures;
    render_facility(&screen,&frame);
    assert(words>n+12&&figures>f+64);
}
static void begin(BoxMenu *m,unsigned zh,enum View page){
    begin_menu(m,&current->profile,zh,page);
    paint(m);
}
static int choose(BoxMenu *m,unsigned index){
    assert(index<m->count);
    here(m)->index=index;
    paint(m);
    int result=confirm(m,current);
    paint(m);
    return result;
}
static void back(BoxMenu *m,unsigned n){
    while(n--)assert(operate(m,current,CANCEL)==2);
}
static void menus(void){
    Hunter *h=fresh(0);
    Profile *p=&h->profile;
    BoxMenu m;
    begin(&m,1,ROOT);
    assert(m.count==6&&operate(&m,h,CANCEL)==-1);
    assert(!choose(&m,2)&&!attempts);
    assert(choose(&m,0)==2);
    assert(p->granted&&p->gear&&p->style==PERSONAL&&p->tickets==5&&writes==1);
    assert(valid(p)&&p->stock[1]==1&&!p->stock[2]&&p->stock[36]==1);
    query(0,SB_TOWN,SB_GU);
    assert(choose(&m,1)==1&&choose(&m,CLASSIC)==2&&p->gear);
    query(0,SB_TOWN,SB_GU);
    assert(choose(&m,0)==2&&!p->gear&&p->style==CLASSIC);
    assert(choose(&m,1)==1&&choose(&m,SUNBREAK)==2);
    query(0,SB_TOWN,SB_STYLE);
    assert(p->style==SUNBREAK&&!p->gear&&p->tickets==5);
    assert(choose(&m,0)==2&&p->gear);
    query(0,SB_TOWN,SB_LOADOUT);
    begin(&m,0,ROOT);
    assert(choose(&m,2)==1&&choose(&m,1)==1&&choose(&m,0)==1&&choose(&m,0)==1&&view(&m)==PICK_GEM);
    assert(m.count==3&&choose(&m,0)==2&&p->outfit.gem[0][0]==36);
    assert(operate(&m,h,ALT)&&!p->outfit.gem[0][0]);
    assert(choose(&m,0)&&choose(&m,0));
    back(&m,3);
    assert(choose(&m,4)==1&&m.count>6);
    assert(operate(&m,h,R)&&m.breakdown);
    paint(&m);back(&m,1);
    assert(choose(&m,5)==1&&m.count==4+SB_TEST_UNLOCK);
    assert(choose(&m,0)==1&&choose(&m,0)==1&&choose(&m,0)==2);
    assert(p->sets==1&&choose(&m,0)==1&&choose(&m,0)==1&&view(&m)==OVERWRITE);
    unsigned commits=writes;
    assert(choose(&m,0)==1&&writes==commits);back(&m,1);
    assert(choose(&m,0)&&choose(&m,0)&&choose(&m,1)==2);
    assert(view(&m)==COMBINATIONS&&writes==commits+1);
    back(&m,1);
    assert(view(&m)==PRESETS);
    unsigned n=writes;
#if SB_TEST_UNLOCK
    Profile backup=*p;
    assert(choose(&m,4)==2&&h->sandbox&&!memcmp(&backup,&h->before_trial,sizeof backup));
    assert(p->stock[53]&&p->stock[46]==7);
    assert(choose(&m,2)&&choose(&m,0)&&operate(&m,h,ALT)&&view(&m)==SUIT);
    assert(operate(&m,h,UP)&&active(&m)==26);
    assert(operate(&m,h,OPEN)&&view(&m)==SKILL_LIST);
    assert(m.inspected.part[LEGS]==30&&p->outfit.part[LEGS]==10);
    assert(m.choice[find_choice(&m,137)]==137);
    paint(&m);back(&m,1);
    assert(choose(&m,4)==2&&p->outfit.part[LEGS]==30);
    back(&m,2);
    assert(writes==n&&choose(&m,5)==1&&choose(&m,4)==2&&!h->sandbox&&writes==n);
    assert(!memcmp(&backup,p,sizeof backup));
    assert(toggle_trial(h)&&writes==n);
    launch();
    query(0,SB_TOWN,SB_LOADOUT);
    assert(!h->sandbox&&!memcmp(&backup,p,sizeof backup));
    begin(&m,0,ROOT);
    assert(choose(&m,5)==1);
#else
    assert(writes==n&&m.count==4);
#endif
    assert(choose(&m,2)==2&&p->style==CLASSIC&&!p->gear);
    assert(choose(&m,5)==1&&choose(&m,3)==2&&!p->gear&&p->style==PERSONAL);
    assert(choose(&m,5)==1&&choose(&m,1)==2&&p->gear&&p->style==SUNBREAK);
    assert(p->tickets==5&&p->stock[36]==1&&p->outfit.gem[0][0]==36);
    assert(operate(&m,h,ACCEPT|CANCEL)==-1&&p->gear);
    printf("PASS equipment, independent settings, one-time grants, sets and trial=%d\n",SB_TEST_UNLOCK);
}



static void loadouts(void){
    Profile p=initial(0);
    configure(&p,1,SUNBREAK);
    Stats s;
    uint8_t levels[SB_LEVELS]={0};
    calculate(&p.outfit,&s);
    assert(s.attack==240&&s.affinity==20&&s.defense==400);
    assert(s.resist[0]==13&&s.resist[4]==3&&s.level[131]==1);
    assert(!equip(&p,WEAPON,2)&&!equip(&p,HEAD,7));
    assert(!socket_gem(&p,WEAPON,1,36)&&!socket_gem(&p,WEAPON,3,36));
    assert(!socket_gem(&p,WEAPON,0,53)&&!socket_gem(&p,WEAPON,0,45));
    assert(socket_gem(&p,WEAPON,0,36)&&!socket_gem(&p,HEAD,0,36));
    calculate(&p.outfit,&s);
    assert(s.attack==243&&s.gems[1]==1&&s.armor[1]==0);
    for(unsigned k=1;k<CAPACITY;k++){
        if(!known(k)){assert(!limit(k)&&!price(k));continue;}
        const Item *it=&catalog[k];
        assert(price(k)&&limit(k)&&it->kind<KIND_COUNT);
        for(unsigned j=0;j<4;j++)if(it->skill[j].id){
            unsigned id=it->skill[j].id;
            assert(id<SKILLS&&skills[id].name.zh&&skills[id].name.en);
            assert(it->skill[j].level>0&&it->skill[j].level<=skills[id].cap);
        }
        p.stock[k]=(uint8_t)limit(k);
    }
    assert(valid(&p)&&dress(&p,11)&&equip(&p,CHARM,32));
    calculate(&p.outfit,&s);
    assert(s.total[1]==9&&s.level[1]==7&&s.attack==274);
    assert(s.armor[1]==5&&s.gems[1]==1&&s.charm[1]==3&&s.resist[0]==3);
    assert(equip(&p,WEAPON,4)&&socket_gem(&p,WEAPON,3,53));
    assert(!socket_gem(&p,HEAD,3,53)&&!socket_gem(&p,WEAPON,2,45));
    assert(socket_gem(&p,WEAPON,0,45)&&in_use(&p.outfit,45)==1&&valid(&p));
    assert(combo(&p,7,1)&&p.sets==128);
    assert(equip(&p,WEAPON,5)&&!p.outfit.rampage&&!p.outfit.gem[0][0]);
    calculate(&p.outfit,&s);
    assert(s.defense==440&&s.attack==406&&s.affinity==-10);
    assert(combo(&p,7,0)&&p.outfit.rampage==53&&valid(&p));
    calculate(&p.outfit,&s);for_blades(&s,levels);
    assert(levels[SB_HELLION]==1&&sb_levels_valid(levels));
    assert(equip(&p,HEAD,16));
    calculate(&p.outfit,&s);for_blades(&s,levels);
    assert(!levels[SB_REDIRECTION]&&s.level[122]==1);
    assert(equip(&p,ARMS,18));
    calculate(&p.outfit,&s);for_blades(&s,levels);
    assert(levels[SB_REDIRECTION]==2);
    assert(dress(&p,26)&&equip(&p,CHARM,34));
    calculate(&p.outfit,&s);for_blades(&s,levels);
    assert(s.total[137]==4&&levels[SB_BERSERK]==2&&levels[SB_STRIFE]==3);
    assert(s.resist[0]==-17&&s.resist[1]==18&&sb_levels_valid(levels));
    assert(dress(&p,21)&&equip(&p,CHARM,31));
    calculate(&p.outfit,&s);for_blades(&s,levels);
    assert(levels[SB_BURST]==3&&levels[SB_WIND]==3&&s.charm[131]==1);
    assert(!equip(&p,PARTS,10)&&!combo(&p,8,1)&&!combo(&p,6,0));
    assert(!socket_gem(&p,HEAD,4,42)&&!socket_gem(&p,PARTS,0,40)&&!socket_gem(&p,1,2,255));
    for(unsigned k=1;k<=5;k++)for(unsigned f=6;f<=26;f+=5){
        assert(dress(&p,f)&&equip(&p,WEAPON,k)&&valid(&p));
        for(unsigned j=0;j<PARTS;j++)for(unsigned t=0;t<=SOCKETS;t++){
            for(unsigned jewel=36;jewel<=53;jewel++){
                Profile temp=p;
                if(!socket_gem(&temp,j,t,jewel)){assert(!memcmp(&p,&temp,sizeof p));continue;}
                assert(valid(&temp));
                calculate(&temp.outfit,&s);for_blades(&s,levels);
                assert(sb_levels_valid(levels));
            }
        }
    }
    puts("PASS 53 keys, socket types, free stock, caps, bonuses, 8 loadouts and W11 settlement");
}
static void smithy(void){
    Hunter *h=fresh(0);
    BoxMenu m;
    begin(&m,0,CATEGORIES);
    assert(!choose(&m,0)&&!attempts&&craft(h,2)==NO_KIT);
    Profile p=h->profile;
    configure(&p,1,CLASSIC);
    assert(apply(h,p)&&choose(&m,0));
    assert(!choose(&m,0)&&craft(h,1)==FULL);
    assert(choose(&m,1)&&view(&m)==ASK&&choose(&m,0)&&!h->profile.stock[2]);
    unsigned count=writes;
    fail_write=1;
    assert(choose(&m,1)&&!choose(&m,1)&&writes==count&&h->profile.tickets==5);
    fail_write=0;
    assert(choose(&m,1)&&h->profile.stock[2]&&h->profile.tickets==2);
    assert(!choose(&m,2)&&craft(h,3)==LOW_FUNDS);
    assert(operate(&m,h,R)&&m.count==25&&operate(&m,h,DOWN));
    assert(active(&m)==11&&operate(&m,h,RIGHT)&&active(&m)==12);
    assert(choose(&m,6)&&choose(&m,1)&&h->profile.stock[12]&&h->profile.tickets==1);
    assert(operate(&m,h,R)&&m.count==5);paint(&m);
    assert(operate(&m,h,R)&&m.count==18&&operate(&m,h,OPEN)&&m.as_skill);
    assert(choose(&m,0)&&choose(&m,1)&&h->profile.stock[36]==2&&!h->profile.tickets);
    assert(craft(h,0)==NO_KIT&&craft(h,255)==NO_KIT&&craft(h,37)==LOW_FUNDS);
    assert(writes==count+3);
    p=h->profile;configure(&p,0,PERSONAL);configure(&p,1,PERSONAL);
    assert(!p.tickets&&p.stock[2]);
    assert(apply(h,p));
    SbSnapshot ss=query(0,SB_DEPART,SB_GU);
    assert(ss.departure&&craft(h,3)==NO_KIT&&!apply(h,h->profile));
    assert(!operate(&m,h,ACCEPT)&&!operate(&m,h,ALT));
    observe_result(h,1,3,0,0);
    assert(!h->reward);
    observe_result(h,1,2,0,0);observe_result(h,2,3,0,0);observe_result(h,1,3,0,8);
    assert(!h->reward&&!h->finished);
    observe_result(h,1,3,1,0);observe_result(h,1,3,0,0);
    assert(h->finished&&!h->reward);
    query(0,SB_TOWN,SB_GU);
    assert(!h->profile.tickets&&!h->finished);
    for(unsigned n=0;n<2;n++){
        query(0,SB_DEPART,SB_GU);query(0,SB_REPORT,SB_GU);
        observe_result(h,2,2,0,0);observe_result(h,2,3,n?3:0,0);observe_result(h,2,3,1,0);
        assert(h->reward);
        query(0,SB_TOWN,SB_GU);query(0,SB_TOWN,SB_GU);
        assert(h->profile.tickets==(n+1)*3);
    }
    query(0,SB_DEPART,SB_GU);h->flags=0;
    observe_result(h,1,2,0,0);observe_result(h,1,3,0,0);query(0,SB_TOWN,SB_GU);
    assert(h->profile.tickets==6);
    query(0,SB_DEPART,SB_GU);observe_result(h,1,2,0,0);
    query(0,SB_TOWN,SB_GU);assert(h->profile.tickets==6);
    puts("PASS smith confirmation and write errors, spending, abandon, failure, duplicate and clear");
}



static void storage_failures(void){
    Hunter *h=fresh(0);
    Profile p=h->profile;
    configure(&p,1,SUNBREAK);
    assert(apply(h,p)&&writes==1&&!apply(h,p));
    p=h->profile;configure(&p,1,CLASSIC);
    fail_write=1;
    assert(!apply(h,p)&&h->profile.style==SUNBREAK&&writes==1);
    fail_write=0;
    assert(apply(h,p)&&writes==2);
    p=h->profile;
    query(1,SB_TOWN,SB_LOCAL);
    assert(current!=h&&!current->profile.granted&&!apply(h,p));
    Profile other=current->profile;
    configure(&other,0,CLASSIC);assert(apply(current,other));
    query(2,SB_TOWN,SB_LOCAL);
    assert(!current->profile.granted&&!current->profile.serial);
    query(0,SB_TOWN,SB_GU);
    assert(!memcmp(&p,&current->profile,sizeof p));
    files[0][1].data[88]^=1;
    launch();query(0,SB_TOWN,SB_LOADOUT);
    assert(h->recovered&&!h->readonly&&h->profile.serial==1&&reads==frees);
    files[0][1].len=9;
    launch();query(0,SB_TOWN,SB_LOADOUT);
    assert(h->recovered&&!h->readonly&&apply(h,h->profile));
    files[0][1].data[3]='3';
    launch();query(0,SB_TOWN,SB_LOCAL);
    assert(h->readonly&&!apply(h,h->profile)&&!attempts&&reads==frees);
    files[0][1].data[3]='2';fail_read=1;
    launch();query(0,SB_TOWN,SB_LOCAL);
    assert(h->readonly&&!attempts);
    fail_read=0;
    p.stock[63]=1;p.check=DIGEST(p);
    memcpy(files[0][1].data,&p,sizeof p);
    launch();query(0,SB_TOWN,SB_LOCAL);
    assert(h->readonly&&!attempts);
    files[0][0].len=0;files[0][1].len=8;
    launch();query(0,SB_TOWN,SB_LOCAL);
    assert(h->readonly&&h->recovered&&!attempts);
    query(1,SB_TOWN,SB_GU);
    assert(current->profile.serial==1&&!current->readonly);
    h=fresh(0);
    Legacy trial={.magic={'S','B','0','1'},.slot=0,.serial=1,.preset=2,.style=1,.source=1};
    trial.level[SB_BURST]=2;trial.check=DIGEST(trial);
    memcpy(legacy[0][0].data,&trial,sizeof trial);
    legacy[0][0].len=sizeof trial;
    launch();
    SbSnapshot old=query(0,SB_TOWN,SB_LOADOUT);
    assert(h->imported&&h->profile.trial_levels&&old.level[SB_BURST]==2&&!attempts);
    p=h->profile;configure(&p,1,SUNBREAK);
    assert(!p.trial_levels&&p.granted&&apply(h,p));
    launch();query(0,SB_TOWN,SB_LOADOUT);
    assert(h->profile.granted&&!h->imported&&!attempts&&h->profile.serial==1);
    assert(!memcmp(&trial,legacy[0][0].data,sizeof trial)&&reads==frees);
    puts("PASS per-slot SB02, stale writes, truncation, future data, bad checksum, read-only import");
}
static SbAction sample[SB_ACTIONS][SB_OPTIONS];
static SbScrollRequest with_moves(unsigned phase){
    SbScrollRequest req={.request=request(0,phase),.tag=SB_SCROLLS_TAG,.catalog=sample};
    req.request.size=sizeof req;
    for(unsigned k=0;k<SB_ACTIONS;k++)for(unsigned i=0;i<(k==3?3u:2u);i++)
        sample[k][i]=(SbAction){{"替换技","Skill"},{"操作说明","Controls"}};
    req.local[0][3]=2;req.local[1][4]=1;
    return req;
}
static void scroll_service(void){
    Hunter *h=fresh(0);
    BoxMenu m;
    begin(&m,1,ROOT);
    assert(!choose(&m,3)&&!attempts);
    SbScrollRequest req=with_moves(SB_TOWN);
    SbScrollSnapshot out={.rules.size=sizeof out};
    req.tag=0;
    assert(!resolve(&req.request,&out.rules)&&!h->scrolls.present);
    req.tag=SB_SCROLLS_TAG;req.local[0][0]=2;
    assert(!resolve(&req.request,&out.rules)&&!h->scrolls.present);
    req.local[0][0]=0;
    assert(!resolve(&req.request,&out.rules)&&h->scrolls.present);
    assert(choose(&m,3)&&choose(&m,1)&&choose(&m,3)&&m.count==3);
    assert(choose(&m,1)&&selection(&h->profile,1,3)==2&&!h->profile.gear);
    assert(operate(&m,h,ALT)&&!h->profile.selections);
    assert(choose(&m,0)&&choose(&m,1)&&selection(&h->profile,1,0)==2);
    assert(h->scrolls.local[1][0]==0);
    req.request.phase=SB_DEPART;out.rules.size=sizeof out;
    assert(!resolve(&req.request,&out.rules)&&out.rules.mode==SB_LOCAL&&out.rules.size==sizeof(SbSnapshot));
    assert(!operate(&m,h,ALT)&&selection(&h->profile,1,0)==2);
    req.request.phase=SB_TOWN;
    assert(!resolve(&req.request,&out.rules));
    Profile next=h->profile;configure(&next,1,SUNBREAK);
    assert(!set_action(&next,0,0,3)&&!set_action(&next,2,2,1)&&!set_action(&next,1,5,1));
    assert(set_action(&next,0,3,2)&&apply(h,next));
    req.request.phase=SB_DEPART;out.rules.size=sizeof out;
    assert(!resolve(&req.request,&out.rules)&&out.rules.size==sizeof out&&out.tag==SB_SCROLLS_TAG);
    assert(out.choice[0][3]==1&&out.choice[1][0]==1&&out.choice[1][4]==1);
    SbScrollSnapshot locked=out;
    req.local[1][4]=0;req.active=1;req.request.phase=SB_REPORT;
    assert(!resolve(&req.request,&out.rules)&&h->scrolls.active==1);
    req.request.phase=SB_DEPART;out.rules.size=sizeof out;
    assert(!resolve(&req.request,&out.rules)&&!memcmp(&locked.choice,&out.choice,sizeof out.choice));
    SbSnapshot base=query(0,SB_DEPART,SB_LOADOUT);
    assert(base.departure==locked.rules.departure);
    SbRequest wrong=request(1,SB_DEPART);
    assert(resolve(&wrong,&base)<0&&current==h);
    const SbEquipment *gear=(const SbEquipment *)rmod_query_interface(SB_EQUIPMENT,1);
    assert(gear&&gear->header.size==sizeof *gear&&gear->header.abi==1);
    SbEquipmentSnapshot e={.size=sizeof e};
    assert(!gear->read(&out.rules,&e)&&e.attack==240&&e.affinity==20&&e.defense==400&&e.resist[0]==13);
    assert(e.revision==base.revision&&e.departure==base.departure);
    SbSnapshot bad[6]={base,base,base,base,base,base};
    bad[0].size--;bad[1].slot++;bad[2].weapon++;bad[3].revision++;bad[4].departure++;bad[5].mode--;
    for(unsigned j=0;j<6;j++)assert(gear->read(bad+j,&e)<0);
    e.size--;assert(gear->read(&base,&e)<0);e.size++;
    query(0,SB_TOWN,SB_LOADOUT);assert(gear->read(&base,&e)<0);
    next=h->profile;configure(&next,0,SUNBREAK);assert(apply(h,next));
    base=query(0,SB_DEPART,SB_STYLE);assert(gear->read(&base,&e)<0);
    query(0,SB_TOWN,SB_STYLE);
    puts("PASS v1 prefix, optional scrolls, per-row defaults, locked departure and equipment identity");
}



static void exercise_pages(BoxMenu *m){
    Profile before=current->profile;
    for(unsigned i=0;i<m->count;i++){
        here(m)->index=i;
        for(unsigned n=0;n<page_count(m);n++){
            m->detail=page_key(m,n);
            paint(m);
        }
        if(view(m)==RECIPES&&m->category!=3){
            assert(operate(m,current,ALT)==1&&m->compare);paint(m);
            assert(operate(m,current,CANCEL)==2&&!m->compare);
        }
        assert(!memcmp(&before,&current->profile,sizeof before));
    }
}
static void navigation(void){
    Hunter *h=fresh(0);
    Profile p=h->profile;configure(&p,1,SUNBREAK);
    for(unsigned i=1;i<CAPACITY;i++)p.stock[i]=(uint8_t)limit(i);
    p.tickets=100;
    assert(apply(h,p));
    SbScrollRequest req=with_moves(SB_TOWN);
    SbSnapshot out={.size=sizeof out};
    assert(!resolve(&req.request,&out));
    unsigned seen=0;
    for(unsigned pass=0;pass<2;pass++){
        BoxMenu m;
        begin(&m,pass,CATEGORIES);
        for(unsigned category=0;category<4;category++){
            assert(choose(&m,category));
            exercise_pages(&m);
            back(&m,1);
        }
        begin(&m,pass,ROOT);
        assert(choose(&m,2)&&choose(&m,0)&&choose(&m,PARTS));
        assert(m.count==35&&view(&m)==ALL_ITEMS);
        exercise_pages(&m);
        assert(operate(&m,h,DOWN)&&active(&m)==5&&operate(&m,h,UP)&&active(&m)==35);
        back(&m,2);
        assert(choose(&m,1)&&choose(&m,WEAPON)&&choose(&m,0));
        assert(m.count==17&&operate(&m,h,RIGHT)&&index_of(&m)==8);
        assert(operate(&m,h,LEFT)&&!index_of(&m));
        exercise_pages(&m);
        back(&m,4);
        assert(choose(&m,3)&&choose(&m,0));
        for(unsigned row=0;row<SB_ACTIONS;row++){
            assert(choose(&m,row));
            exercise_pages(&m);
            back(&m,1);
        }
        back(&m,2);
        query(0,SB_DEPART,SB_LOADOUT);
        Profile before=h->profile;
        m.reader=9;m.detail=BASIC;
        assert(page_count(&m)==4&&read_page(&m,&before,LEFT)&&m.detail==SCROLL_BLUE);
        assert(read_page(&m,&before,OPEN)&&view(&m)==ARMORY&&m.count==PARTS);
        assert(read_page(&m,&before,UP)&&active(&m)==CHARM);
        exercise_pages(&m);
        assert(read_page(&m,&before,ACCEPT)&&view(&m)==SKILL_LIST);
        assert(read_page(&m,&before,R)&&m.breakdown);
        paint(&m);
        assert(read_page(&m,&before,CANCEL)==2&&read_page(&m,&before,ALT)==-2);
        assert(read_page(&m,&before,CANCEL|ACCEPT)==-1&&!memcmp(&before,&h->profile,sizeof before));
        assert(!operate(&m,h,ALT)&&!operate(&m,h,ACCEPT));
        assert(!resolve(&req.request,&out));
    }
    uint32_t seed=0x20270101u;
    const unsigned keys[]={UP,DOWN,RIGHT,LEFT,ACCEPT,ACCEPT,ACCEPT,CANCEL,CANCEL,OPEN,ALT,L,R,ZL,ZR,ALT|CANCEL};
    for(unsigned round=0;round<4;round++){
        BoxMenu m;
        p=h->profile;
        p.tickets=999;p.stock[36]=2;
        assert(apply(h,p));
        begin(&m,round&1,round<2?ROOT:CATEGORIES);
        for(unsigned n=0;n<12000;n++){
            seed=seed*1664525u+1013904223u;
            if(operate(&m,h,keys[seed>>28])<0)begin_menu(&m,&h->profile,round&1,round<2?ROOT:CATEGORIES);
            assert(valid(&h->profile)&&m.count&&m.count<=CAPACITY&&index_of(&m)<m.count&&m.depth<STACK);
            seen|=1u<<view(&m);
            if(!(n%23))paint(&m);
        }
    }
    printf("PASS bilingual reader, grids, comparison, skill sources, 48000 controller inputs (views %x)\n",seen);
}

static void preview_point(float x,float y){
    assert(x>=36&&x<=462&&y>=181&&y<=894);
}
static void preview_triangle(float x,float y,float x1,float y1,float x2,float y2,Ink ink){
    assert(ink);
    preview_point(x,y);preview_point(x1,y1);preview_point(x2,y2);
}
static void model_views(void){
    RmHudFrame hud=frame;hud.triangle=preview_triangle;
    Brush b={&hud,0,0,1,1};
    BoxMenu m={0};Preview v={.m=&m};
    assert(!turn_model(&m,1u<<21,4));
    m.trail[0].view=ARMORY;
    assert(turn_model(&m,1u<<23,4)&&m.turn==143&&m.sheathed);
    assert(turn_model(&m,1u<<21,4)&&m.turn==0&&!m.sheathed);
    for(int i=0;i<40;i++)turn_model(&m,1u<<20,0);
    assert(m.tilt==14);
    for(int i=0;i<40;i++)turn_model(&m,1u<<22,0);
    assert(m.tilt==-14);
    int high=0;
    for(unsigned id=1;id<=5;id++){
        Outfit *o=&v.proposed.outfit;o->part[0]=(uint8_t)id;o->part[CHARM]=31;
        for(unsigned part=HEAD;part<=LEGS;part++)o->part[part]=(uint8_t)(5*id+part);
        for(m.sheathed=0;m.sheathed<=1;m.sheathed++)
        for(m.tilt=-14;m.tilt<=14;m.tilt+=14)
        for(m.turn=0;m.turn<144;m.turn++){
            int n=spin_preview(&b,&v);
            assert(n>200&&n<MAX_FACES);
            if(n>high)high=n;
        }
    }
    printf("PASS 4320 equipment preview views within bounds, peak %d faces\n",high);
}

static void native_focus(void){
    for(int smith=0;smith<2;smith++){
        unsigned type=smith?0x000e0001u:0x00160001u;
        unsigned text=smith?0x3du:0x75u;
        for(unsigned byte=0;byte<256;byte++){
            unsigned resource=type|(byte<<8);
            assert(native_command(smith,0,resource,text));
            assert(!native_command(smith,0,resource|0xffu,text));
            assert(!native_command(smith,0,resource^0x10000u,text));
        }
        assert(native_command(smith,0,type,text));
        assert(native_command(smith,0,type,text|0xffff0000u));
        for(unsigned i=1;i<6;i++)assert(!native_command(smith,i,type,text));
        assert(!native_command(smith,0,type|0xffu,text));
        assert(!native_command(smith,0,type,text-1));
        assert(!native_command(!smith,0,type,text));
        assert(!native_command(smith,0,0,0));
    }
    assert(native_command(0,0,0x0016a401,0xffff0075));
    /* Both custom selectors leave the native menu ticking at row three. */
    assert(!native_command(0,3,0x001600ff,0xffff00df));
    assert(!native_command(1,3,0x000e00ff,0x70));
    puts("PASS native item-box and smithy command ownership");
}

int main(void){native_focus();model_views();abi_and_validation();menus();loadouts();smithy();storage_failures();scroll_service();navigation();rmod_shutdown();return 0;}
