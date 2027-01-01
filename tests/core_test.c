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
        snprintf(name,sizeof name,"box_%d_%c.bin",i,'a'+j);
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
    assert(!strncmp(path,"loadout_",8) && len==sizeof(Profile));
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
    .asset_free=release,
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
    return (SbRequest){sizeof(SbRequest),slot,SB_DB,phase,STYLE_FLAGS,SB_DB_MASK,"rise-db"};
}
static SbSnapshot query(unsigned slot,unsigned phase,unsigned mode){
    SbRequest in=request(slot,phase);
    SbSnapshot out={.size=sizeof out};
    assert(!service()->resolve(&in,&out));
    assert(out.size==sizeof out && out.slot==slot && out.weapon==SB_DB && out.mode==mode);
    assert(out.valid==(mode==SB_LOADOUT?SB_DB_MASK:0));
    assert((out.departure!=0)==(mode==SB_LOADOUT));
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
static const RmHudFrame hud={
    .size=sizeof(RmHudFrame),.version=RM_HUD_VERSION,.width=1920,.height=1080,
    .rect=rect,.circle=circle,.triangle=triangle,.text=text,.measure=measure
};
static void paint(BoxMenu *m){
    assert(current&&m->count&&index_of(m)<m->count&&m->depth<STACK);
    Facility screen={.open=1,.connected=current->connected,.profile=current->profile,
        .flags=current->flags,.sandbox=current->sandbox,.menu=*m,.scrolls=current->scrolls,
        .basic={.name="Hunter",.hr=202,.hp=100,.stamina=100}};
    unsigned n=words,f=figures;
    render_facility(&screen,&hud);
    assert(words>n+12&&figures>f+64);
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


/* A tiny RM test double. There is no save, game image or process access.
 * Fail on every write outside the selected cursor and ephemeral hit fields. */
enum { INFO=0x1000, BODY=0x3000, PM=0x8000, GAME=0x8400, MANAGER=0x8800,
       TABLE=0x8c00, BOX=0x10000, WIDGET=0x9000, BITS=0xe000, OBJECT=0xd000,
       HIT=0xa000, ZONE=0xb000, PART=0xb400, FACTOR=0xbb00 };
static uint8_t bytes[0x30000];
static unsigned invalid_gear,stock,guest_writes;
static void word_at(unsigned a,uint32_t x){assert(a+4<sizeof bytes);memcpy(bytes+a,&x,4);}
static void short_at(unsigned a,uint16_t x){assert(a+2<sizeof bytes);memcpy(bytes+a,&x,2);}
static int memread(const RmHostApi *h,uint32_t a,void *p,int n){
    assert(h==&api&&n>0&&n<=4096);
    if(a>=sizeof bytes||(unsigned)n>sizeof bytes-a)return -1;
    memcpy(p,bytes+a,(size_t)n);return 0;
}
static int read32(const RmHostApi *h,uint32_t a,uint32_t *p){
    switch(a){
    case PLAYER_MANAGER:*p=PM;break;
    case GAME_CONTROL:*p=GAME;break;
    case SLOT_MANAGER:*p=MANAGER;break;
    case EQUIPMENT_TABLE:*p=TABLE;break;
    case GU_BOX:*p=BOX;break;
    case ITEM_BOX:*p=0x100;break;
    default:return memread(h,a,p,4);
    }
    return 0;
}
static int memwrite(const RmHostApi *h,uint32_t a,const void *p,int n){
    assert(h==&api&&((a==WIDGET+392&&n==6)||(a==HIT+0x90&&n==2)||(a==FACTOR&&n==4)));
    memcpy(bytes+a,p,(size_t)n);guest_writes++;
    return 0;
}
static int call(const RmHostApi *h,uint32_t fn,const uint32_t *a,int n,uint32_t *result){
    assert(h==&api&&n==4);*result=0;
    switch(fn){
    case 0x275a30:*result=invalid_gear?0:INFO;break;
    case 0x13f03c:*result=OBJECT;break;
    case 0xdb5c4:*result=3;break;
    case 0xdb7e0:*result=100;break;
    case 0xdbe74:*result=a[0]==INFO+0x18?0:100;break;
    case 0x199048:*result=stock;break;
    case 0xbab60:*result=ZONE;break;
    case GU_LIMIT:*result=2000;break;
    case GU_ROW:*result=BOX+28+44*a[2];break;
    case GU_WORN:*result=a[1]==0;break;
    }
    return 0;
}
static uint32_t args[6],answer;
static unsigned next_calls,expect_weak,competitor;
static int get_arg(const RmHostApi *a,RmCallHandle *c,int i,uint32_t *out){
    (void)a;(void)c;assert(i>=0&&i<6);*out=args[i];return 0;
}
static int result(const RmHostApi *a,RmCallHandle *c,uint32_t *out){
    (void)a;(void)c;*out=answer;return 0;
}
static int set_result(const RmHostApi *a,RmCallHandle *c,uint32_t out){
    (void)a;(void)c;answer=out;return 0;
}
static int next_call(const RmHostApi *a,RmCallHandle *c){
    (void)a;(void)c;next_calls++;assert(half(HIT+0x90)==40+expect_weak);
    if(competitor)short_at(HIT+0x90,97);
    return 0;
}
static void fixture(void){
    api.guest_read_u32=read32;api.guest_read_bytes=memread;
    api.guest_write_bytes=memwrite;api.guest_call=call;
    api.call_result=result;api.call_set_result=set_result;api.call_arg=get_arg;api.call_next=next_call;
    memset(bytes,0,sizeof bytes);
    invalid_gear=stock=guest_writes=0;
    word_at(PM+28,BODY);word_at(BODY,NATIVE_HUNTER);word_at(BODY+0x13c4,INFO);
    word_at(INFO,NATIVE_INFO);word_at(OBJECT,0xc100);
    bytes[INFO+1236]=SB_DB;
    for(unsigned i=0;i<PARTS;i++){
        unsigned row=INFO+0x18+i*44;
        short_at(row+4,(uint16_t)(piece_kind(i)+64));short_at(row+6,(uint16_t)(200+i));
    }
    word_at(INFO+0x18c,BITS);
    for(unsigned i=0;i<82;i++){
        unsigned j=i%7,at=BOX+28+44*(i*23);
        short_at(at+4,(uint16_t)(piece_kind(j)+32));short_at(at+6,(uint16_t)(10+i));
    }
    word_at(WIDGET+0x40,3);word_at(WIDGET+0x74,5);word_at(WIDGET+0x58,2);
    word_at(WIDGET+392,0x0a0a0000);
    short_at(WIDGET+398,20);short_at(WIDGET+400,2000);
}
static Hunter *setup(void){
    fixture();
    Hunter *h=fresh(0);
    SbScrollRequest req=with_moves(SB_TOWN);
    SbScrollSnapshot out={.rules.size=sizeof out};
    assert(!resolve(&req.request,&out.rules)&&h->scrolls.present&&participating(h));
    assert(capture(h,1));
    return h;
}
static void projection(void){
    Hunter *h=setup();
    Profile p=h->profile;
    Gear g=h->gear;
    assert(valid(&p)&&p.stock[1]&&p.stock[6]&&p.stock[7]&&p.stock[8]&&!p.stock[9]);
    Piece *w=g.piece;
    w->power=200;w->affinity=-5;w->element[0]=1;w->element[1]=5;
    w->amount[0]=w->amount[1]=20;
    assert(w->holes[0]==4&&w->holes[1]==2&&w->holes[2]==1&&w->special==3);
    assert(!convert_tree(0,10,0).level&&!convert_tree(18,-3,0).level&&!convert_tree(999,9,0).level);
    assert(convert_tree(18,12,0).level==4&&convert_tree(18,12,1).level==3);
    assert(convert_gem(94,3,2).level==1&&convert_gem(94,15,2).level==1&&convert_gem(18,5,3).level==2);
    for(unsigned j=0;j<PARTS;j++)memset(w[j].skill,0,sizeof w[j].skill);
    w[1].skill[0]=(Grant){1,6};w[2].skill[0]=(Grant){6,7};
    w[3].skill[0]=(Grant){13,5};w[4].skill[0]=(Grant){15,2};
    w[5].skill[0]=(Grant){56,4};w[5].skill[1]=(Grant){67,3};
    w[6].skill[0]=(Grant){1,2};
    w[0].original[0]=(NativeGem){123,{{1,1}}};
    Stats a;
    calculate(&g,&p.db.outfit,&a);
    assert(a.attack==230&&a.affinity==35&&a.level[1]==7&&a.total[1]==9);
    assert(a.defense==555&&a.resist[0]==23&&a.resist[2]==3);
    assert(a.amount[0]==28&&a.amount[1]==23&&a.source[0][1]==1);
    assert(!change_charm(&p,&g,2)&&!change_charm(&p,&g,6));
    assert(change_charm(&p,&g,1));
    assert(!socket_gem(&p,&g,0,2,6)&&!socket_gem(&p,&g,0,3,7));
    assert(socket_gem(&p,&g,0,0,NO_GEM));
    calculate(&g,&p.db.outfit,&a);
    assert(a.attack==225&&a.total[1]==6&&a.level[104]==3&&!a.gems[1]);
    assert(socket_gem(&p,&g,0,0,6)&&!socket_gem(&p,&g,0,1,6));
    assert(socket_gem(&p,&g,0,0,0));
    assert(socket_gem(&p,&g,CHARM,0,6)&&change_charm(&p,&g,0)&&!in_use(&p.db.outfit,6));
    p.stock[16]=1;
    assert(socket_gem(&p,&g,0,SOCKETS,16)&&!socket_gem(&p,&g,1,SOCKETS,16));
    assert(socket_gem(&p,&g,0,0,7)&&!socket_gem(&p,&g,1,0,16));
    assert(combo(&p,&g,2,1)&&valid(&p));
    g.piece[0].series++;
    assert(!combo(&p,&g,2,0));
    reconcile(&p.db.outfit,&g);
    assert(!p.db.outfit.gem[0][0]&&!p.db.outfit.rampage);
    g.piece[0].series--;
    assert(combo(&p,&g,2,0)&&p.db.outfit.gem[0][0]==7&&p.db.outfit.rampage==16);
    /* Different GU rolls often share a series. Reject a stale preset
     * without touching the decorations on any other piece. */
    assert(socket_gem(&p,&g,CHARM,0,6)&&combo(&p,&g,3,1));
    g.piece[CHARM].charm_traits^=1u<<16;
    assert(!combo(&p,&g,3,0));reconcile(&p.db.outfit,&g);
    assert(!in_use(&p.db.outfit,6)&&in_use(&p.db.outfit,7));
    g.piece[CHARM].charm_traits^=1u<<16;
    g.piece[CHARM].holes[1]^=1;
    assert(!combo(&p,&g,3,0));
    assert(change_charm(&p,&g,1)&&combo(&p,&g,4,1));
    g.piece[CHARM].charm_traits^=2;
    assert(combo(&p,&g,4,0));
    p.db.outfit.gem[1][2]=254;assert(!valid(&p));
    puts("PASS GU identity, jewel budget, charm replacement, caps, numeric stats and loadout revalidation");
}

static void ownership(void){
    fixture();launch();
    SbRequest req=request(0,SB_TOWN);
    for(unsigned flags=0;flags<32;flags++){
        if(follows(flags))continue;
        SbSnapshot out={.size=sizeof out};req.flags=flags;
        assert(!resolve(&req,&out)&&out.mode==SB_LOCAL&&!current&&!probes&&!attempts);
    }
    assert(!rmod_query_interface(SB_EQUIPMENT,1));
    query(0,SB_TOWN,SB_LOCAL);
    Hunter *h=current;
    assert(participating(h));
    frame+=8;assert(!participating(h));
    query(0,SB_TOWN,SB_LOCAL);assert(participating(h));
    invalid_gear=1;
    query(0,SB_DEPART,SB_LOCAL);
    assert(!h->in_quest&&!participating(h));
    invalid_gear=0;
    query(0,SB_TOWN,SB_LOCAL);
    req.flags=SB_GUILD|SB_EQUIPPED;
    SbSnapshot off={.size=sizeof off};
    assert(!resolve(&req,&off)&&!participating(h));
    h=setup();
    Profile p=h->profile;
    assert(change_charm(&p,&h->gear,1)&&socket_gem(&p,&h->gear,0,0,8));
    assert(set_action(&p,0,3,1)&&!set_action(&p,0,0,3)&&!set_action(&p,2,0,1));
    assert(apply(h,p));
    SbScrollRequest depart=with_moves(SB_DEPART);
    SbScrollSnapshot out={.rules.size=sizeof out};
    assert(!resolve(&depart.request,&out.rules)&&out.rules.size==sizeof out&&out.rules.mode==SB_LOADOUT);
    assert(out.rules.departure&&out.rules.valid==SB_DB_MASK&&out.rules.level[SB_WHISPERER]==3);
    assert(out.rules.level[SB_REDIRECTION]==0&&out.choice[0][3]==0&&out.choice[1][4]==1);
    assert(!active_body(h)&&h->in_quest&&!editable(h)&&!apply(h,h->profile));
    assert(!select_hunter(1)&&craft(h,1)==LOCKED);
    SbSnapshot again=query(0,SB_DEPART,SB_LOADOUT);
    assert(again.departure==out.rules.departure);
    SbRequest report=request(0,SB_REPORT);report.flags=OWNER_FLAGS;
    for(unsigned bit=1;bit<=16;bit<<=1){
        report.flags=OWNER_FLAGS^bit;
        assert(!resolve(&report,&again)&&!active_body(h));
    }
    report.flags=OWNER_FLAGS;
    word_at(BODY+0x13c8,1);
    assert(!resolve(&report,&again)&&!active_body(h));
    word_at(BODY+0x13c8,0);
    assert(!resolve(&report,&again)&&owns_body(h));
    h->stats.attack=143;args[0]=INFO+4;args[1]=0;
    answer=105;short_at(INFO+0x150,100);
    base_answer(NULL,&api,NULL);assert(answer==105);
    answer=100;base_answer(NULL,&api,NULL);assert(answer==143);
    args[0]=INFO+16;answer=100;base_answer(NULL,&api,NULL);assert(answer==100);
    args[0]=INFO+4;args[1]=31;answer=1;
    skill_answer(NULL,&api,NULL);assert(answer==1); /* virtual mod effect */
    word_at(BITS+0x3dc,1u<<31);skill_answer(NULL,&api,NULL);assert(!answer);
    h->stats.level[65]=4;args[1]=163;skill_answer(NULL,&api,NULL);assert(answer==1);
    assert(bridged(&h->stats,65)==1);
    args[1]=164;answer=0;skill_answer(NULL,&api,NULL);assert(!answer);
    h->stats.level[65]=1;assert(bridged(&h->stats,65)==-1);
    h->stats.level[8]=2;h->stats.level[7]=3;
    args[1]=HIT;args[2]=0x3020;args[3]=PART;args[4]=BODY;args[5]=FACTOR;
    word_at(HIT+12,BODY);word_at(HIT+48,0x20020);
    short_at(HIT+144,40);bytes[HIT+84]=2;
    bytes[ZONE]=45;word_at(BODY+0x2b70,100);
    word_at(FACTOR,0x3fa00000);expect_weak=30;
    critical(NULL,&api,NULL);
    assert(half(HIT+144)==40&&next_calls==1&&guest_writes==3);
    float f;memcpy(&f,bytes+FACTOR,4);assert(f>1.399f&&f<1.401f);
    competitor=1;critical(NULL,&api,NULL);assert(half(HIT+144)==97&&next_calls==2);
    short_at(HIT+144,40);competitor=expect_weak=0;
    unsigned before=guest_writes;
    args[4]=BODY+4;critical(NULL,&api,NULL);
    assert(next_calls==3&&guest_writes==before);
    args[4]=BODY;word_at(MANAGER+64,1);
    assert(!owns_body(h));
    critical(NULL,&api,NULL);assert(next_calls==4&&guest_writes==before);
    word_at(MANAGER+64,0);
    report.flags=STYLE_FLAGS;
    assert(!resolve(&report,&again)&&!active_body(h));
    query(0,SB_TOWN,SB_LOCAL);
    assert(!h->in_quest&&editable(h)&&!active_body(h)&&!h->actor&&!h->subject);
    puts("PASS standalone, timeout, failure, two scrolls, departure freeze, local ownership, tiers and crit chain");
}
static void storage_failures(void){
    Hunter *h=setup();
    assert(!writes&&craft(h,2)==MISSING&&craft(h,1)==FULL);
    stock=1;read_materials(&h->gear);
    assert(craft(h,2)==CRAFT_OK&&h->profile.serial==1&&writes==1);
    fail_write=1;assert(craft(h,3)==UNSAVED&&!h->profile.stock[3]&&writes==1);
    fail_write=0;assert(craft(h,3)==CRAFT_OK&&writes==2);
    Profile p=h->profile;p.slot=1;assert(!apply(h,p));
    launch();h=select_hunter(1);assert(!h->profile.serial&&!h->profile.stock[2]);
    h=select_hunter(0);assert(h->profile.serial==2&&h->profile.stock[3]);
    files[0][1].data[70]^=1;
    launch();h=select_hunter(0);assert(h->recovered&&!h->readonly&&h->profile.serial==1);
    files[0][1].data[0]='Z';
    launch();h=select_hunter(0);assert(h->readonly&&!editable(h));
    files[0][1]=(File){0};files[0][0].len=5;
    launch();h=select_hunter(0);assert(h->readonly&&!attempts);
    fail_read=1;launch();h=select_hunter(0);assert(h->readonly&&!attempts);
    h=setup();assert(!h->readonly);
    uint32_t old[92]={0};
    memcpy(old,"SB02",4);old[1]=1;old[89]=2;old[91]=DIGEST(old);
    legacy[0][0].len=sizeof old;memcpy(legacy[0][0].data,old,sizeof old);
    /* A transient legacy read error must not seed SB03 with defaults. */
    fail_read=1;launch();h=select_hunter(0);
    assert(h->readonly&&!apply(h,h->profile)&&!attempts);
    fail_read=0;
    launch();h=select_hunter(0);
    assert(selection(&h->profile,0,0)==2&&!writes);
    assert(apply(h,h->profile)&&!memcmp(legacy[0][0].data,old,sizeof old));
    assert(h->profile.stock[1]==1);
#if SB_TEST_UNLOCK
    Profile original=h->profile;
    unsigned old_writes=writes;
    assert(toggle_trial(h)&&h->sandbox);
    for(unsigned i=1;i<CAPACITY;i++)assert(h->profile.stock[i]==catalog[i].limit);
    assert(apply(h,h->profile)&&toggle_trial(h)&&!h->sandbox);
    assert(!memcmp(&original,&h->profile,sizeof original)&&old_writes==writes);
#endif
    puts("PASS starter quantities, proof-only crafting, A/B recovery, failed write, migration, trial isolation");
}

static void select_row(BoxMenu *m,unsigned i){
    assert(i<m->count);here(m)->index=i;
    if(view(m)==BROWSE)assert(browse_piece(m));
    paint(m);
}
static void click(BoxMenu *m,unsigned i){
    select_row(m,i);assert(operate(m,current,ACCEPT)>0);paint(m);
}
static void back(BoxMenu *m,unsigned n){
    while(n--)assert(operate(m,current,CANCEL)==2);
}
static void navigation(void){
    for(unsigned zh=0;zh<2;zh++){
        Hunter *h=setup();
        BoxMenu m;
        begin_menu(&m,h,zh,ROOT);
        assert(m.count==7+SB_TEST_UNLOCK);
        click(&m,0);
        for(unsigned part=0;part<PARTS;part++){
            select_row(&m,part);
            for(unsigned k=0;k<5;k++){assert(operate(&m,h,ZR));paint(&m);}
            assert(operate(&m,h,OPEN));paint(&m);
            assert(operate(&m,h,ACCEPT));paint(&m);back(&m,1);
        }
        back(&m,1);
        click(&m,1);assert(view(&m)==BROWSE);
        for(unsigned part=0;part<PARTS;part++){
            assert(m.part==part&&m.count>=8);
            for(unsigned i=0;i<m.count;i++)select_row(&m,i);
            assert(operate(&m,h,OPEN));paint(&m);back(&m,1);
            assert(operate(&m,h,R));paint(&m);
        }
        assert(operate(&m,h,RIGHT)&&index_of(&m)==8);
        unsigned target=m.vault.slot[index_of(&m)];
        assert(target==23*7*8&&confirm(&m,h)==-3);
        Piece *candidate=&m.gear.piece[0];
        assert(!position_native(WIDGET,target,1900,0,candidate));
        assert(position_native(WIDGET,target,2000,0,candidate));
        assert(half(WIDGET+396)==target/100&&bytes[WIDGET+392]==target%10);
        assert(!position_native(WIDGET,target,2000,0,candidate));
        short_at(BOX+28+44*target+6,988);
        assert(!confirm(&m,h)&&!attempts);
        back(&m,1);assert(!memcmp(&m.gear,&h->gear,sizeof m.gear));
        click(&m,3);click(&m,1);assert(h->profile.db.outfit.charm==1);
        click(&m,2);click(&m,0);click(&m,0);
        assert(view(&m)==PICK_GEM);
        for(unsigned i=0;i<m.count;i++)select_row(&m,i);
        click(&m,find_choice(&m,7));
        assert(h->profile.db.outfit.gem[0][0]==7);
        assert(operate(&m,h,ALT)&&!h->profile.db.outfit.gem[0][0]);back(&m,2);
        click(&m,4);click(&m,1);click(&m,3);click(&m,2);
        assert(selection(&h->profile,1,3)==3);
        assert(operate(&m,h,ALT)&&!selection(&h->profile,1,3));back(&m,2);
        click(&m,5);assert(operate(&m,h,ALT));paint(&m);
        assert(operate(&m,h,ALT)&&view(&m)==OVERWRITE);paint(&m);
        click(&m,1);click(&m,0);back(&m,1);
        click(&m,6);assert(view(&m)==SKILL_LIST);back(&m,1);
        begin_menu(&m,h,zh,CATEGORIES);paint(&m);
        for(unsigned c=0;c<3;c++){
            click(&m,c);
            for(unsigned i=0;i<m.count;i++)select_row(&m,i);
            click(&m,0);click(&m,1);back(&m,1);
        }
        Profile before=h->profile;
        begin_menu(&m,h,zh,ROOT);m.reader=9;
        list_choices(&m,&h->profile);m.detail=BASIC;
        for(unsigned i=0;i<4;i++){paint(&m);assert(read_page(&m,&before,RIGHT));}
        assert(read_page(&m,&before,OPEN));paint(&m);
        assert(read_page(&m,&before,ACCEPT));paint(&m);
        for(unsigned k=0;k<4096;k+=7){
            if(view(&m)!=SKILL_LIST)assert(read_page(&m,&before,ACCEPT));
            read_page(&m,&before,k);
        }
        assert(read_page(&m,&before,ALT)==-2);
        assert(!memcmp(&before,&h->profile,sizeof before));
    }
    puts("PASS bilingual UI, part lists, 2000-slot grid, stale target, preview, smithy, pages and reader");
}
int main(void){
    native_focus();abi_and_validation();projection();ownership();storage_failures();navigation();
    rmod_shutdown();assert(reads==frees);
    return 0;
}
