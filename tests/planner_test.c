/* Run with the private Switch 16.0.1 catalog. No game process needed. */
#include <assert.h>
#include <stdlib.h>
#define SB_PLANNER
#include "../src/core.c"

static unsigned lookup(unsigned part,unsigned id){
    for(unsigned k=1;k<ITEM_COUNT;k++)if(items[k].part==part&&items[k].id==id)return k;
    abort();
}
static PlanFile disk[2];
static int fail;
static int side(const char *p){
    assert(!strcmp(p,"plan_0_a.bin")||!strcmp(p,"plan_0_b.bin"));
    return p[7]=='b';
}
static int exists(const RmHostApi *a,const char *path){
    (void)a;return disk[side(path)].tag!=0;
}
static int save_file(const RmHostApi *a,const char *path,const void *data,int len){
    (void)a;assert(len==sizeof(PlanFile));
    if(fail)return -1;
    memcpy(disk+side(path),data,len);return 0;
}
static int read_file(const RmHostApi *a,const char *path,void **buf,int *len,int max){
    (void)a;*len=sizeof(PlanFile);assert(*len<=max);
    *buf=malloc(*len);memcpy(*buf,disk+side(path),*len);return 0;
}
static void quiet(const RmHostApi *a,int level,const char *msg){
    (void)a;(void)level;(void)msg;
}
/* Exercise RM query ownership without any game files. */
enum { PLAYER=0x2000, LOCAL=0x3000, GU_SKILLS=0x5000, SLOT=0x6000, ACTORS=0x7000, CTRL=0x8000 };
static uint32_t inputs[2],mock_value;
static unsigned character;
static int word_read(const RmHostApi *a,uint32_t addr,uint32_t *v){
    (void)a;*v=0;
    switch(addr){
    case PLAYER_MANAGER:*v=ACTORS;break;
    case SLOT_MANAGER:*v=SLOT;break;
    case GAME_CONTROL:*v=CTRL;break;
    case SLOT+64:*v=character;break;
    case ACTORS+28:*v=LOCAL;break;
    case LOCAL:*v=NATIVE_HUNTER;break;
    case LOCAL+0x13c4:*v=PLAYER;break;
    case PLAYER:*v=NATIVE_INFO;break;
    case PLAYER+0x18c:*v=GU_SKILLS;break;
    case GU_SKILLS+0x3dc:*v=1u<<31;break;
    }
    return 0;
}
static int read_mem(const RmHostApi *a,uint32_t addr,void *dest,int n){
    (void)a;memset(dest,0,n);
    if(addr==PLAYER+1236)*(uint8_t *)dest=SB_DB;
    if(addr==PLAYER+0x1c)*(uint8_t *)dest=SB_DB+7;
    if(addr==PLAYER+336)*(uint8_t *)dest=90;
    return 0;
}
static int get_player(const RmHostApi *a,uint32_t fn,const uint32_t *p,int n,uint32_t *v){
    (void)a;assert(fn==0x275a30&&n==4&&p[0]==ACTORS);
    *v=PLAYER;return 0;
}
static int param(const RmHostApi *a,RmCallHandle *c,int i,uint32_t *v){
    (void)a;(void)c;*v=inputs[i];return 0;
}
static int rm_original(const RmHostApi *a,RmCallHandle *c,uint32_t *v){
    (void)a;(void)c;*v=mock_value;return 0;
}
static int replace(const RmHostApi *a,RmCallHandle *c,uint32_t v){
    (void)a;(void)c;mock_value=v;return 0;
}
static SbSnapshot request(unsigned phase,unsigned flags){
    SbRequest req={sizeof req,0,SB_DB,phase,flags,SB_DB_MASK,"rise-db"};
    SbSnapshot out={.size=sizeof out};
    assert(!resolve(&req,&out));return out;
}
static int base_value(unsigned k,unsigned before){
    inputs[1]=k;mock_value=before;base_answer(NULL,host,NULL);return (int32_t)mock_value;
}
static void passive_tests(void){
    for(unsigned rank=0;rank<=5;rank++)for(int i=0;i<=9;i++){
        Stats s={.element={i,0},.amount={100,0}};
        s.level[101]=s.level[102]=s.level[109]=s.level[110]=s.level[111]=rank;
        blessings(&s);
        int cap=i==3||i==5?3:i==1||i==2||i==4||i==9?2:0;
        assert(s.amount[0]==100+5*((int)rank>cap?cap:(int)rank));
        assert(!s.amount[1]&&s.resist[4]==(rank<4?(int)rank:4)&&s.resist[2]==s.resist[4]);
        assert(element_code(element_code(i))==i);
    }
    Stats dual={.element={3,9},.amount={33,24}};
    dual.level[111]=5;dual.level[102]=1;
    blessings(&dual);assert(dual.amount[0]==37&&dual.amount[1]==25);
}
static void battle(Plan set){
    native_ready=1;
    assert(request(SB_DEPART,STYLE_FLAGS).mode==SB_LOCAL); /* no record */
    PlanFile next=planner.file;
    set.part[6]=lookup(6,1);
    set.gem[0][0]=lookup(NORMAL,139);
    set.gem[0][1]=lookup(NORMAL,142);
    set.gem[0][2]=lookup(NORMAL,168);
    set.gem[1][0]=lookup(NORMAL,1);
    set.ramp=lookup(RAMP,5);
    next.live=set;plan_save(&planner,next);
    assert(request(SB_DEPART,STYLE_FLAGS&~SB_LOCAL_ON).mode==SB_LOCAL);
    assert(request(SB_DEPART,STYLE_FLAGS&~SB_GUILD).mode==SB_LOCAL);
    assert(request(SB_DEPART,STYLE_FLAGS&~SB_EQUIPPED).mode==SB_LOCAL);
    character=1;assert(request(SB_DEPART,STYLE_FLAGS).mode==SB_LOCAL);character=0;
    PlanFile saved=disk[0];
    disk[0].version++;disk[0].check=DIGEST(disk[0]);
    assert(request(SB_DEPART,STYLE_FLAGS).mode==SB_LOCAL&&planner.readonly);
    disk[0]=saved;
    disk[0].live.part[0]=ITEM_COUNT;disk[0].check=DIGEST(disk[0]);
    assert(request(SB_DEPART,STYLE_FLAGS).mode==SB_LOCAL&&!current->in_quest);
    disk[0]=saved;
    SbSnapshot s=request(SB_DEPART,STYLE_FLAGS);
    assert(s.mode==SB_LOADOUT&&s.level[SB_HELLION]==1&&s.level[SB_PROLONG]==3);
    assert(s.level[SB_WHISPERER]==0&&s.valid==SB_DB_MASK&&s.revision==1);
    inputs[0]=PLAYER+4;
    assert(base_value(0,90)==90);
    request(SB_REPORT,OWNER_FLAGS);
    assert(owns_body(current));
    assert(base_value(0,90)==332&&base_value(1,0)==10);
    assert(base_value(3,0)==4&&base_value(5,0)==55);
    assert(base_value(7,0)==981&&base_value(8,0)==-2);
    assert(base_value(12,0)==-3);
    Planner viewOnly;
    observe_hunt(&viewOnly,current,0);
    assert(viewOnly.readonly&&!memcmp(&viewOnly.file.live,&set,sizeof set));
    assert(observe_input(&viewOnly,OPEN)==1&&viewOnly.page==SOCKET_LIST);
    assert(observe_input(&viewOnly,UP)==3&&viewOnly.part==7);
    assert(observe_input(&viewOnly,ACCEPT)==1&&viewOnly.page==SUMMARY);
    observe_input(&viewOnly,DOWN);observe_input(&viewOnly,RIGHT);
    assert(viewOnly.rank!=0&&observe_input(&viewOnly,CANCEL)==2);
    assert(viewOnly.page==SOCKET_LIST&&observe_input(&viewOnly,ALT|ACCEPT)==-2);
    assert(observe_input(&viewOnly,CANCEL)==-1);
    assert(!memcmp(&saved,disk,sizeof saved)&&!memcmp(&set,&current->hunt_plan,sizeof set));
    assert(base_value(0,105)==105); /* other RM already answered */
    inputs[1]=31;mock_value=1;skill_answer(NULL,host,NULL);assert(!mock_value);
    inputs[1]=29;mock_value=1;skill_answer(NULL,host,NULL);assert(mock_value);
    inputs[0]=PLAYER+8;assert(base_value(0,90)==90);
    inputs[0]=PLAYER+4;character=1;assert(base_value(0,90)==90);character=0;
    memset(disk,0,sizeof disk);
    assert(request(SB_DEPART,STYLE_FLAGS).departure==s.departure&&base_value(0,90)==332);
    observe_hunt(&viewOnly,current,1);
    assert(viewOnly.page==SOCKET_LIST&&!memcmp(&set,&viewOnly.file.live,sizeof set));
    request(SB_REPORT,STYLE_FLAGS);assert(base_value(0,90)==90);
    request(SB_TOWN,0);assert(!current->in_quest&&!current->actor&&!current->subject);
    assert(!current->hunt_plan.part[0]);
    inputs[1]=31;mock_value=1;skill_answer(NULL,host,NULL);assert(mock_value&&base_value(0,90)==90);
    /* The two games use different numeric codes for ice and dragon. */
    saved.live.part[0]=lookup(0,314);
    saved.live.ramp=0;
    memset(saved.live.gem[0],0,sizeof saved.live.gem[0]);
    saved.check=DIGEST(saved);disk[0]=saved;
    assert(request(SB_DEPART,STYLE_FLAGS).mode==SB_LOADOUT);
    request(SB_REPORT,OWNER_FLAGS);
    assert(base_value(3,0)==5&&base_value(5,0)==35);
    request(SB_TOWN,STYLE_FLAGS);assert(!active_body(current));
    memset(disk,0,sizeof disk);plan_start(0);
}
int main(void){
    static RmHostApi mock={.log=quiet,.guest_read_u32=word_read,.guest_read_bytes=read_mem,
        .guest_call=get_player,.call_result=rm_original,.call_set_result=replace,.call_arg=param,
        .data_read=read_file,.data_exists=exists,.data_write=save_file,.asset_free=free};
    host=&mock;
    assert(ITEM_COUNT==584);
    Plan p={.part={lookup(0,481)}};
    assert(legal_plan(&p)&&room(&p,0,3)==3&&items[p.part[0]].attack==310);
    unsigned compatible=0;
    for(unsigned k=1;k<ITEM_COUNT;k++){
        const Entry *e=items+k;
        assert(e->part<=RAMP&&e->id);
        if(e->part<=FLOWER){
            Plan tmp=p;change_piece(&tmp,e->part,k);assert(legal_plan(&tmp));
            for(unsigned j=0;j<3;j++)assert(e->holes[j]<=4);
        }else if(e->part==RAMP)compatible+=fit(k,3,1);
        else assert(fit(k,4,0)&&!fit(k,e->size-1,0)&&!fit(k,3,1));
    }
    assert(compatible==25);
    p.ramp=lookup(RAMP,4);assert(!legal_plan(&p));
    p.ramp=lookup(RAMP,5);assert(legal_plan(&p)&&items[p.ramp].effect==264);
    for(unsigned i=0;i<3;i++)p.gem[0][i]=lookup(NORMAL,167);
    p.part[1]=lookup(1,501);p.gem[1][0]=lookup(NORMAL,167);
    p.part[2]=lookup(2,506);assert(!legal_plan(&p));p.part[2]=0;
    Stats stats;plan_stats(&p,&stats);
    assert(stats.total[1]==8&&stats.level[1]==7);
    change_piece(&p,1,0);assert(!p.gem[1][0]);
    Plan wind={.part={p.part[0]}};
    for(unsigned i=1;i<=5;i++)wind.part[i]=lookup(i,334);
    wind.gem[0][0]=lookup(NORMAL,1);
    plan_stats(&wind,&stats);
    assert(stats.level[111]==5&&stats.level[30]==3&&stats.level[1]==1);
    unsigned levels=0;
    for(unsigned i=1;i<SKILLS;i++){
        unsigned cap=planSkills[i].cap;
        assert(cap<=7);
        if(!cap)continue;
        levels+=cap;
        for(unsigned j=0;j<=cap;j++)
            assert(planText[i][j].zh&&*planText[i][j].zh&&planText[i][j].en&&*planText[i][j].en);
    }
    assert(levels==459);
    passive_tests();battle(wind);
    plan_start(0);
    plan_list(&planner,ITEM_LIST);
    planner.cursor=planner.count-1;
    plan_input(&planner,ZR);
    assert(plan_preview(&planner).part[0]==p.part[0]&&planner.file.live.part[0]!=p.part[0]);
    plan_input(&planner,RIGHT);assert(!planner.offset);
    PlanFile next=planner.file;next.live=p;
    plan_save(&planner,next);
    next=planner.file;next.live.ramp=0;
    fail=1;plan_save(&planner,next);assert(planner.file.live.ramp);
    fail=0;plan_save(&planner,next);
    plan_start(0);assert(planner.file.revision==2&&!planner.file.live.ramp);
    PlanFile backup=disk[0];
    Planner m=planner;
    m.file.live=wind;
    plan_input(&m,ZR);assert(m.page==SUMMARY);
    plan_input(&m,DOWN);assert(m.offset==1);
    plan_input(&m,RIGHT);assert(m.rank==1);
    plan_input(&m,LEFT);assert(m.rank==5);
    plan_input(&m,ACCEPT);assert(!m.rank);
    plan_input(&m,ZR);assert(m.offset==12);
    plan_input(&m,CANCEL);assert(m.page==PART_LIST&&!memcmp(&m.file.live,&wind,sizeof wind));
    plan_input(&m,ACCEPT);plan_input(&m,ALT);
    assert(m.sorted&&plan_key(&m)==wind.part[0]);
    for(unsigned i=1;i<m.count;i++)assert(plan_score(m.choices[i-1])>=plan_score(m.choices[i]));
    plan_input(&m,CANCEL);plan_input(&m,OPEN);plan_input(&m,ACCEPT);
    assert(m.page==GEM_LIST);
    for(unsigned i=1;i<=4;i++){
        plan_input(&m,ALT);
        assert(m.filter==i&&m.count>1&&m.choices[0]==0);
        for(unsigned j=1;j<m.count;j++)assert(items[m.choices[j]].size==i);
    }
    plan_input(&m,ALT);assert(!m.filter);
    plan_input(&m,CANCEL);plan_input(&m,CANCEL);
    assert(!memcmp(&m.file.live,&wind,sizeof wind));
    plan_input(&m,ALT);m.file.mask=1;m.file.sets[0]=p;
    plan_input(&m,ALT);assert(m.confirm==1);
    plan_input(&m,CANCEL);assert(!m.confirm&&m.file.mask==1&&m.file.revision==2);
    plan_input(&m,OPEN);assert(m.confirm==2);
    plan_input(&m,DOWN);assert(!m.cursor);
    fail=1;plan_input(&m,ACCEPT);assert(m.file.mask==1&&m.notice==2);
    fail=0;plan_input(&m,OPEN);plan_input(&m,ACCEPT);
    assert(!m.file.mask&&m.file.revision==3&&!memcmp(&m.file.live,&wind,sizeof wind));
    disk[0]=backup;
    disk[1].check++;
    plan_start(0);assert(planner.file.revision==1&&planner.file.live.ramp);
    disk[0].check++;
    plan_start(0);assert(planner.readonly);
    puts("PASS quest isolation, local stats, village restoration, catalog, jewel restrictions, caps, preview, write failure and recovery");
}
