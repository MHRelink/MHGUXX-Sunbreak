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
enum { HIT=0x9000, FACTOR=0xa000 };
enum { RAW=0xb000, ELEMENT=0xb004, TARGET=0xc000, PART=0xd000, ROW=0xe000 };
static float raw_out,element_out;
static unsigned edge_pair[2]={100,0},edge_colour,deny_pair;
static unsigned hit_flags,hit_seed,peer_crit;
enum { QUEST_TEST=0x17000, ROSTER_TEST=0x18000 };
static unsigned quest_id,local_area,luna_id=2,luna_hp=100,step_bits;
static uint32_t inputs[8],mock_value,roll_factor;
static uint16_t local_affinity,expected_affinity;
static int peer_override;
static int hit_write(const RmHostApi *a,uint32_t addr,const void *data,int n){
    (void)a;
    if(addr==LOCAL+0x2774&&n==8){
        if(deny_pair)return -1;
        memcpy(edge_pair,data,8);
    }
    else if(addr==LOCAL+0x13f0&&n==4)memcpy(&edge_colour,data,4);
    else if(addr==HIT+0x90&&n==2)memcpy(&local_affinity,data,2);
    else if(addr==FACTOR&&n==4)memcpy(&roll_factor,data,4);
    else if(addr==RAW&&n==4)memcpy(&raw_out,data,4);
    else if(addr==ELEMENT&&n==4)memcpy(&element_out,data,4);
    else abort();
    return 0;
}
static int roll_next(const RmHostApi *a,RmCallHandle *call){
    (void)a;(void)call;
    assert(local_affinity==expected_affinity);
    if(peer_override)local_affinity=97;
    return 0;
}
static unsigned character,peer_edge,native_edge;
static RmHitInfo hit_info;
static int mock_settle(const RmHostApi *api,RmCallHandle *call,RmHitInfo *out){
    (void)api;(void)call;*out=hit_info;return 0;
}
static float part_result;
static int part_read(const RmHostApi *api,RmCallHandle *call,RmF32 *rate){
    (void)api;(void)call;
    assert(rate->target==RM_FP_RESULT&&!rate->index);
    rate->value=part_result;return 0;
}
static int part_write(const RmHostApi *api,RmCallHandle *call,const RmF32 *rate){
    (void)api;(void)call;
    part_result=rate->value;return 0;
}
static int word_read(const RmHostApi *a,uint32_t addr,uint32_t *v){
    (void)a;*v=0;
    switch(addr){
    case RAW:memcpy(v,&raw_out,4);break;
    case ELEMENT:memcpy(v,&element_out,4);break;
    case LOCAL+0x2774:*v=edge_pair[0];break;
    case LOCAL+0x2778:*v=edge_pair[1];break;
    case LOCAL+0x13f0:*v=edge_colour;break;
    case GU_SKILLS+0x3dc+20:
    case GU_SKILLS+0x3dc+24:
    case GU_SKILLS+0x3dc+8:*v=native_edge;break;
    case TARGET+0x1428:*v=PART;break;
    case 0x188ad90:*v=QUEST_TEST;break;
    case QUEST_TEST+224:*v=quest_id;break;
    case 0x1851fe0:*v=ROSTER_TEST;break;
    case ROSTER_TEST+28:*v=TARGET;break;
    case PART+0x370:*v=luna_hp;break;
    case LOCAL+0x1c:*v=step_bits;break;
    case HIT+72:*v=hit_flags;break;
    case GU_SKILLS+0x3dc+16:*v=(1u<<(149%32))|(1u<<(148%32));break;
    case HIT+12:*v=LOCAL;break;
    case HIT+48:*v=0x20020;break;
    case FACTOR:*v=roll_factor;break;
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
static uint16_t peer_jewels[3];
static int read_mem(const RmHostApi *a,uint32_t addr,void *dest,int n){
    (void)a;memset(dest,0,n);
    if(addr==LOCAL+0x13d6&&n==2)*(uint16_t *)dest=100;
    if(addr==PART+0x3bc&&n==2)*(uint16_t *)dest=256;
    if(addr==HIT+80)*(uint8_t *)dest=46;
    if(addr==HIT+146)*(uint8_t *)dest=hit_seed;
    if(addr==TARGET+46576)*(uint8_t *)dest=luna_id;
    if(addr==LOCAL+0x1054)*(uint8_t *)dest=local_area;
    if(addr==TARGET+0x1054)*(uint8_t *)dest=1;
    if(addr==QUEST_TEST+80)*(uint8_t *)dest=2;
    if(addr==CTRL+0x48)*(uint8_t *)dest=17;
    if(addr==ROW+7)*(uint8_t *)dest=35;
    if(addr==ROW+5)*(uint8_t *)dest=10;
    if(addr==HIT+0x90&&n==2)memcpy(dest,&local_affinity,2);
    if(addr==PLAYER+1236)*(uint8_t *)dest=SB_DB;
    if(addr==PLAYER+0x1c)*(uint8_t *)dest=SB_DB+7;
    if(n==2&&addr>=PLAYER+0x22&&addr<=PLAYER+0x26&&!(addr&1))
        memcpy(dest,peer_jewels+(addr-PLAYER-0x22)/2,2);
    if(addr==PLAYER+336)*(uint8_t *)dest=90;
    return 0;
}
static int get_player(const RmHostApi *a,uint32_t fn,const uint32_t *p,int n,uint32_t *v){
    if(fn==GAUGE_COLOUR){assert(n==2&&p[0]==LOCAL);*v=p[1]>100?2:1;return 0;}
    if(fn==0xbab60){*v=ROW;return 0;}
    if(fn==0x2864c4){*v=p[1]==149?peer_crit:p[1]==peer_edge;return 0;}
    if(fn==0x27c90c){*v=0;return 0;}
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
static int has_marker,sets,deletes,fail_write;
static const char *peer_version;
static int mod_loaded(const RmHostApi *a,const char *id){
    assert(a==host&&!strcmp(id,"gu-levels"));return peer_version!=NULL;
}
static const char *mod_version(const RmHostApi *a,const char *id){
    assert(mod_loaded(a,id));return peer_version;
}
static int marked(const RmHostApi *a,const char *key){
    assert(a==host&&!strcmp(key,"sunbreak.db.owner.v1"));return has_marker;
}
static int mark(const RmHostApi *a,const char *key,const void *data,int n){
    assert(!marked(a,key)&&n==1&&!memcmp(data,"1",1));
    if(fail_write)return -1;
    sets++;has_marker=1;return 0;
}
static int unmark(const RmHostApi *a,const char *key){
    assert(marked(a,key));deletes++;has_marker=0;return 0;
}
static void report_book(unsigned page,unsigned flags,unsigned tag){
    SbScrollRequest req={.request={sizeof req,0,SB_DB,SB_REPORT,flags,SB_DB_MASK,"rise-db"},
                         .tag=tag,.active=page};
    SbSnapshot out={.size=sizeof out};
    assert(!resolve(&req.request,&out));
}
static void resentment_tests(void){
    assert(!dragon_points(PLAYER));
    peer_jewels[0]=3360;peer_jewels[1]=3371;peer_jewels[2]=10070;
    assert(!dragon_points(PLAYER));
    peer_jewels[0]=3361;peer_jewels[1]=3370;
    assert(dragon_points(PLAYER)==11);
    peer_jewels[0]=3370;
    assert(dragon_points(PLAYER)==20);
    memset(peer_jewels,0,sizeof peer_jewels);
    Hunter saved=*current;
    peer_version="0.9.28";request(SB_REPORT,OWNER_FLAGS);assert(!has_marker);
    peer_version="1.0.0";fail_write=1;request(SB_REPORT,OWNER_FLAGS);assert(!has_marker);
    fail_write=0;request(SB_REPORT,OWNER_FLAGS);assert(has_marker);
    int prior=sets;
    current->stats=(Stats){0};
    for(unsigned berserk=0;berserk<=2;berserk++){
        current->frozen.level[SB_BERSERK]=berserk;
        for(unsigned rank=0;rank<=5;rank++){
            int bonus=5*(int)rank;
            current->stats.level[4]=rank;
            report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);
            assert(conditional_value(current,0,300,60,100,60,0)==300+(berserk?bonus:0));
            assert(conditional_value(current,0,300,100,100,100,0)==300+(berserk?bonus:0));
            assert(conditional_value(current,0,300,60,100,80,0)==300+bonus);
            assert(conditional_value(current,0,300,0,100,80,0)==300);
            assert(conditional_value(current,1,10,60,100,60,0)==10);
            report_book(0,OWNER_FLAGS,SB_SCROLLS_TAG);
            assert(conditional_value(current,0,300,60,100,60,0)==300);
            assert(conditional_value(current,0,300,60,100,80,0)==300+bonus);
        }
    }
    report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);assert(current->berserk_pool);
    report_book(2,OWNER_FLAGS,SB_SCROLLS_TAG);assert(!current->berserk_pool);
    report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);
    report_book(1,OWNER_FLAGS,0);assert(!current->berserk_pool);
    report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);
    request(SB_REPORT,OWNER_FLAGS);assert(!current->berserk_pool);
    report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);
    report_book(1,STYLE_FLAGS,SB_SCROLLS_TAG);assert(!current->berserk_pool&&!active_body(current));
    assert(!has_marker&&sets==prior);
    peer_version=NULL;
    *current=saved;
}
static void passive_tests(void){
    Hunter owner={0};
    owner.frozen.mode=SB_LOADOUT;
    owner.frozen.size=sizeof(SbSnapshot);
    owner.stats.level[125]=2;owner.stats.level[134]=3;
    SbStatusSnapshot ext={0};
    ext.scroll.rules.size=sizeof ext;
    send_frozen(&owner,&ext.scroll.rules);
    assert(ext.status_tag==SB_STATUS_TAG&&ext.foray==2&&ext.trigger==3&&!ext.scroll.tag);
    SbSwapSnapshot swap={0};
    swap.status.scroll.rules.size=sizeof swap;
    owner.stats.level[113]=2;owner.stats.level[115]=3;
    send_frozen(&owner,&swap.status.scroll.rules);
    SbVitalSnapshot vital={0};
    vital.swap.status.scroll.rules.size=sizeof vital;
    owner.stats.level[101]=4;owner.stats.level[117]=3;
    send_frozen(&owner,&vital.swap.status.scroll.rules);
    SbMantleSnapshot mantle={0};
    mantle.vital.swap.status.scroll.rules.size=sizeof mantle;
    owner.stats.level[139]=3;owner.stats.level[142]=2;owner.stats.level[143]=1;
    send_frozen(&owner,&mantle.vital.swap.status.scroll.rules);
    SbConditionSnapshot condition={0};
    SbSnapshot *request=&condition.mantle.vital.swap.status.scroll.rules;
    request->size=sizeof condition;
    owner.stats.level[9]=5;owner.stats.level[122]=1;
    send_frozen(&owner,request);
    assert(request->size==sizeof condition&&condition.condition_tag==SB_CONDITION_TAG);
    assert(condition.latent==5&&condition.redirect==1&&!request->level[SB_REDIRECTION]);
    SbDragonSnapshot dragon={0};
    request=&dragon.condition.mantle.vital.swap.status.scroll.rules;
    request->size=sizeof dragon;
    owner.stats.level[141]=3;owner.stats.level[114]=2;
    owner.stats.level[103]=1;owner.stats.resist[3]=-15;
    send_frozen(&owner,request);
    assert(request->size==sizeof dragon&&dragon.dragon_tag==SB_DRAGON_TAG);
    assert(dragon.conversion==3&&dragon.furious==2&&dragon.heart==1&&dragon.resist[3]==-15);
    SbBloodSnapshot blood={0};
    request=&blood.dragon.condition.mantle.vital.swap.status.scroll.rules;
    request->size=sizeof blood;owner.stats.level[144]=3;
    send_frozen(&owner,request);
    assert(request->size==sizeof blood&&blood.blood_tag==SB_BLOOD_TAG&&blood.awakening==3);
    SbSurvivalSnapshot survival={0};
    request=&survival.blood.dragon.condition.mantle.vital.swap.status.scroll.rules;
    request->size=sizeof survival;owner.stats.level[132]=2;
    send_frozen(&owner,request);
    assert(request->size==sizeof survival&&survival.survival_tag==SB_SURVIVAL_TAG&&
           survival.guts==2&&survival.blood.awakening==3);
    SbBasesSnapshot packet={0};
    request=&packet.survival.blood.dragon.condition.mantle.vital.swap.status.scroll.rules;
    request->size=sizeof packet;owner.stats.base[0]=34100;owner.stats.base[5]=(4u<<24)|480000;
    send_frozen(&owner,request);
    assert(request->size==sizeof packet&&packet.bases_tag==SB_BASES_TAG);
    assert(packet.base[0]==34100&&packet.base[5]==((4u<<24)|480000)&&packet.survival.guts==2);
    assert(break_reached(0x03020100,0,1,0)&&!break_reached(0x03020100,0,1,1));
    assert(!break_reached(0x03020100,1,2,1)&&break_reached(0x03020100,0,2,1));
    assert(mantle.mantle_tag==SB_MANTLE_TAG&&mantle.powder==3&&mantle.heaven==2&&mantle.extra_wire==1);
    assert(vital.vital_tag==SB_VITAL_TAG&&vital.kushala==4&&vital.lust==3);
    assert(swap.swap_tag==SB_SWAP_TAG&&swap.mail==3&&swap.dereliction==2);
    assert(swap.status.status_tag==SB_STATUS_TAG&&swap.status.trigger==3&&swap.status.foray==2);
    ext.status_tag=0;ext.scroll.rules.size=sizeof ext.scroll;owner.custom=1;
    send_frozen(&owner,&ext.scroll.rules);
    assert(ext.scroll.tag==SB_SCROLLS_TAG&&!ext.status_tag);
    Poison *a=poison_slot(&owner,0x1000,1);
    *a=(Poison){.target=0x1000,.left=30};
    assert(poison_slot(&owner,0x1080,1)!=a&&!poison_slot(&owner,0x1080,0));
    assert(poison_slot(&owner,0x1000,0)==a);
    owner.stats.level[100]=2;
    assert(bridged(&owner.stats,62)==1);
    for(unsigned i=0;i<4;i++)for(unsigned n=0;n<=4;n++){
        unsigned skill=(unsigned[]){18,20,19,21}[i];
        unsigned mask=(unsigned[]){2,1,4,0x20000}[i];
        Gear g={0};Stats s;
        g.piece[0].element[0]=6+i;
        g.piece[0].element[1]=6+(i+1)%4;
        g.piece[0].amount[0]=47;g.piece[0].amount[1]=25;
        g.piece[1].skill[0]=(Grant){skill,n};
        calculate(&g,&(Outfit){0},&s);
        assert(s.amount[0]==((int[]){47,50,53,61,61})[n]&&s.amount[1]==25);
        assert(buildup_scale(n,mask,47)==((float[]){1,1.1f,1.15f,1.2f,1})[n]);
        assert(buildup_scale(n,mask,0)==1&&buildup_scale(n,0,47)==1);
        assert(buildup_scale(n,mask|0x20000000,47)==1);
        g.piece[0].amount[0]=0;
        calculate(&g,&(Outfit){0},&s);assert(!s.amount[0]);
    }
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
    /* Same-type hands share one optional wire slot, not one working value. */
    for(unsigned j=0;j<3;j++){
        Gear pair={0};Stats both;
        pair.piece[0].element[0]=pair.piece[0].element[1]=5;
        pair.piece[0].amount[0]=40;
        pair.piece[0].amount[1]=((int[]){0,40,25})[j];
        pair.piece[1].skill[0]=(Grant){17,4};
        pair.piece[1].skill[1]=(Grant){111,3};
        calculate(&pair,&(Outfit){0},&both);
        blessings(&both);
        assert(both.amount[0]==54&&both.amount[1]==((int[]){0,54,35})[j]);
        assert(both.base[5]==(j==2?0u:((4u<<24)|506000u)));
    }
}
static void conditional_tests(Plan wind){
    Hunter h={0};
    Stats *s=&h.stats;
    CombatClock *c=&h.clock;
    for(unsigned count=0;count<=5;count++){
        Plan p=wind;
        for(unsigned i=1;i<=5;i++)p.part[i]=lookup(i,i<=count?334:336);
        p.ramp=0;Stats ref;plan_stats(&p,&ref);
        p.ramp=lookup(RAMP,24);plan_stats(&p,s);
        assert(s->affinity==ref.affinity+(int)count*5);
        p.ramp=lookup(RAMP,23);plan_stats(&p,s);
        assert(s->defense==ref.defense+(count<5?30-(int)count*5:0));
    }
    *s=(Stats){.element={5,9}};
    s->level[4]=5;s->level[5]=3;s->level[10]=3;
    assert(conditional_value(&h,0,200,90,100,91,0)==225);
    assert(conditional_value(&h,0,200,90,100,90,3)==220);
    assert(conditional_value(&h,0,200,0,100,90,1)==200);
    for(unsigned i=0;i<179;i++)advance_clock(c,1,1);
    assert(!roll_bonus(&h));
    advance_clock(c,1,1);
    assert(conditional_value(&h,1,35,90,100,90,0)==35&&roll_bonus(&h)==30);
    for(unsigned i=0;i<59;i++)advance_clock(c,1,0);
    advance_clock(c,1,1);
    assert(c->full>=180);advance_clock(c,1,0);assert(!c->full);
    h.ramp=VALSTRAX;
    for(unsigned i=1;i<=5;i++){
        int threshold=(int[]){0,50,50,70,70,80}[i];
        s->level[103]=i;
        assert(conditional_value(&h,0,200,threshold,100,0,1)==((int[]){0,220,220,220,230,240}[i]));
        assert(conditional_value(&h,0,200,threshold+1,100,0,0)==200);
        assert(conditional_value(&h,3,4,threshold,100,0,0)==4);
        assert(conditional_value(&h,4,9,threshold,100,0,0)==0);
        assert(conditional_value(&h,5,55,threshold,100,0,0)==66);
        assert(conditional_value(&h,6,45,threshold,100,0,0)==0);
        assert(conditional_value(&h,12,-5,threshold,100,0,0)==(i==1?30:50));
    }
    s->level[103]=0;
    for(unsigned i=1;i<=5;i++){
        s->level[91]=i;
        assert(conditional_value(&h,0,200,35,100,0,0)==((int[]){0,200,210,210,220,260}[i]));
        assert(conditional_value(&h,7,500,35,100,0,0)==((int[]){0,550,550,600,600,500}[i]));
        assert(conditional_value(&h,0,200,36,100,0,0)==200);
    }
    s->level[116]=3;
    recovery_tick(c,5,1);assert(!c->recovery);
    recovery_tick(c,4,1);assert(c->recovery==1800);
    assert(conditional_value(&h,0,200,80,100,0,4)==238);
    assert(conditional_value(&h,5,50,80,100,0,4)==54);
    assert(conditional_value(&h,6,40,80,100,0,4)==46);
    for(int i=0;i<300;i++)recovery_tick(c,4,6);
    assert(!c->recovery);
    /* One swap can remove multiple debuffs. Empty swaps must not refresh. */
    for(unsigned lv=1;lv<=3;lv++){
        s->level[116]=lv;
        recovery_tick(c,4|0x1c00,1);
        assert(!c->recovery);
        recovery_tick(c,0,1);assert(c->recovery==1800);
        recovery_tick(c,0,6);assert(c->recovery==1794);
        assert(conditional_value(&h,0,200,80,100,0,0)==209+3*(int)lv);
        assert(conditional_value(&h,5,50,80,100,0,0)==51+(int)lv);
        assert(conditional_value(&h,6,40,80,100,0,0)==40+2*(int)lv);
        recovery_tick(c,1,1);recovery_tick(c,0,1);
        assert(c->recovery==1800);
        *c=(CombatClock){0};
    }
    h.ramp=GROWTH;*c=(CombatClock){0};
    for(int i=0;i<=5;i++){
        assert(conditional_value(&h,0,200,100,100,0,0)==((int[]){200,205,210,220,240,240}[i]));
        assert(conditional_value(&h,7,500,100,100,0,0)==((int[]){500,520,540,560,600,600}[i]));
        for(int j=0;j<3000;j++)advance_clock(c,6,0);
    }
    assert(!daora_bonus(c));
    for(unsigned i=1;i<=6;i++){
        daora_contact(c);
        for(unsigned j=0;j<179;j++)advance_clock(c,1,0);
        assert(daora_bonus(c)==(i<5?5:15));
    }
    advance_clock(c,1,0);assert(!daora_bonus(c));
    unsigned rolls=0;for(unsigned i=0;i<10000;i++)rolls+=brutal_roll(c);
    assert(rolls>2300&&rolls<2700);
}
static void hitzone_tests(void){
    assert(physical_scale(ANTI_WYVERN,2)==1.05f);
    assert(physical_scale(ANTI_AERIAL,1026)==1.05f);
    assert(physical_scale(ANTI_AERIAL,27)==1.05f&&physical_scale(ANTI_WYVERN,27)==1);
    assert(physical_scale(ANTI_AQUATIC,1044)==1.05f);
    assert(physical_scale(ANTI_AQUATIC,82)==1.05f&&physical_scale(ANTI_WYVERN,82)==1.05f);
    assert(physical_scale(ANTI_BEAST,1303)==1.05f&&physical_scale(ANTI_BEAST,57)==1);
    assert(physical_scale(ANTI_SMALL,4097)==1.5f&&physical_scale(ANTI_WYVERN,4105)==1);
    assert(!(family(36)&AQUATIC)&&!(family(49)&AQUATIC));
    assert(!family(0)&&!family(4196)&&!family(0xffff)&&!family(258));
    assert(physical_scale(0,2)==1&&physical_scale(ANTI_AQUATIC,2)==1);
    assert(element_column(0x10)==3&&element_column(0x20)==4&&element_column(0x200)==5);
    assert(element_column(0x40)==6&&element_column(0x80)==7);
    assert(!element_column(0x30)&&!element_column(4)&&!element_column(0x20010));
    assert(positive_roll(60,159,0,0)&&!positive_roll(60,160,0,0));
    assert(!positive_roll(-5,0,0,0)&&!positive_roll(25,19,1,20));
    assert(positive_roll(25,44,1,20)&&!positive_roll(25,45,1,20));
    assert(elemental_scale(19,0,3,ELEMBANE)==1);
    float r=elemental_scale(20,0,2,ELEMBANE);
    assert(r==1.125f&&r==elemental_scale(24,0,2,ELEMBANE));
    r=elemental_scale(25,3,3,ELEMBANE);
    assert(r>1.5208f&&r<1.521f);
    assert(elemental_scale(0,3,3,ELEMBANE)==1);
    for(unsigned i=0;i<=3;i++){
        r=elemental_scale(10,i,3,ELEMBANE);
        assert(r>=.9999f+.05f*i&&r<=1.0001f+.05f*i);
    }
}
static int set_arg(const RmHostApi *a,RmCallHandle *c,int i,uint32_t v){
    (void)a;(void)c;assert(i==1);inputs[i]=v;return 0;
}
static int gauge_call(const RmHostApi *a,RmCallHandle *c){
    (void)a;(void)c;assert(!edge_scope.owner);return 0;
}
static void gauge_tests(void){
    unsigned tested=0;
    for(unsigned i=1;i<ITEM_COUNT;i++){
        const Entry *e=items+i;
        if(e->part)continue;
        tested++;
        unsigned previous=0;
        for(unsigned lv=0;lv<=5;lv++){
            BladeGauge g=make_gauge(e->sharp,e->takumi,lv);
            assert(g.cap&&g.cap<=400&&g.cap>=previous&&(!lv||g.cap-previous<=10));
            for(unsigned j=0;j<7;j++){
                unsigned start=j?g.ends[j-1]:0;
                assert(start<=g.ends[j]);
                if(start<g.ends[j])assert(blade_band(&g,start+1)==j&&blade_band(&g,g.ends[j])==j);
            }
            if(e->id==481)assert(g.cap==350+10*lv&&g.ends[5]==320);
            if(e->id==307)assert(g.ends[5]==(lv>2?370:350+10*lv)&&g.cap==350+10*lv);
            if(e->id==325)assert(g.cap==400);
            previous=g.cap;
        }
    }
    assert(tested==66);
    BladeGauge original=current->gauge;
    const Entry *e=items+lookup(0,481);
    current->gauge=make_gauge(e->sharp,e->takumi,5);
    edge_pair[0]=190;edge_pair[1]=200;edge_colour=2;
    deny_pair=1;bind_gauge(current);assert(!current->gauge.actor&&edge_colour==2);
    deny_pair=0;bind_gauge(current);
    assert(edge_pair[0]==390&&edge_pair[1]==400&&edge_colour==6);
    inputs[0]=LOCAL;inputs[1]=320;mock_value=2;gauge_colour(NULL,host,NULL);assert(mock_value==5);
    inputs[1]=321;gauge_colour(NULL,host,NULL);assert(mock_value==6);
    inputs[0]=LOCAL+4;inputs[1]=320;gauge_colour(NULL,host,NULL);assert(mock_value==6);
    edge_pair[0]=300;edge_colour=5;bind_gauge(current);assert(edge_pair[0]==300);
    unbind_gauge(current);assert(edge_pair[0]==100&&edge_pair[1]==200&&edge_colour==1);
    edge_pair[1]=0;edge_colour=0;current->gauge=original;inputs[0]=PLAYER+4;
}
static void edge_tests(void){
    for(unsigned rank=0;rank<=3;rank++){
        unsigned total=0,ordinary=0;
        for(unsigned a=0;a<100;a++)for(unsigned b=0;b<100;b++){
            total+=!!saving(rank,rank,1,a,b);
            ordinary+=!!saving(rank,rank,0,a,b);
        }
        assert(total==((unsigned[]){0,2800,5500,9000})[rank]);
        assert(ordinary==((unsigned[]){0,1000,2500,5000})[rank]);
    }
    Hunter saved=*current;
    current->stats=(Stats){0};
    current->stats.level[23]=current->stats.level[25]=3;
    inputs[0]=PLAYER+4;
    inputs[1]=16;
    for(unsigned lv=0;lv<=4;lv++){
        current->stats.level[101]=lv;
        mock_value=0;skill_answer(NULL,host,NULL);assert(mock_value==(lv==4));
    }
    current->stats.level[101]=0;
    inputs[1]=177;native_edge=1u<<(177%32);
    for(unsigned lv=0;lv<=3;lv++){
        current->stats.level[81]=lv;
        mock_value=1;skill_answer(NULL,host,NULL);assert(mock_value==(lv==3));
    }
    part_get=part_read;part_set=part_write;current->vital=1;
    for(unsigned lv=1;lv<=3;lv++){
        current->stats.level[81]=lv;
        inputs[0]=PLAYER+4;mock_value=0;skill_answer(NULL,host,NULL);assert(mock_value==1);
        inputs[0]=HIT;part_target=HIT+4;part_result=1.3f;
        part_rate(NULL,host,NULL);assert(part_result==1.3f);
        part_target=HIT;part_result=1.5f;
        part_rate(NULL,host,NULL);assert(part_result==1.5f);
        part_result=1.3f;part_rate(NULL,host,NULL);part_rate(NULL,host,NULL);
        assert(part_result==((float[]){0,1.1f,1.2f,1.3f}[lv]));
    }
    inputs[0]=PLAYER+4;part_target=0;part_get=NULL;part_set=NULL;
    current->stats.level[81]=0;native_edge=0;
    {
        RmHostApi api=*host;api.hit_context=mock_settle;
        current->stats.level[112]=3;
        CombatClock original=current->clock;current->clock=(CombatClock){0};
        hit_info=(RmHitInfo){.attack=HIT,.attacker=LOCAL,.attacker_is_player=1,.is_local=1,
            .target=TARGET,.target_id=1,.motion_value=9,.positive=1,.pending_count=1,
            .attribution=1,.settle_id=1,.hp_loss=30,.part=1};
        const SbBloodblight *svc=(const SbBloodblight *)rmod_query_interface(SB_BLIGHT,SB_ABI);
        assert(svc&&!svc->token(LOCAL)&&!svc->token(LOCAL+4));
        SbRequest poll={sizeof poll,current->profile.slot,SB_DB,SB_BLIGHT_POLL,0,SB_DB_MASK,"rise-db"};
        SbVitalPulse out={.rules={.size=sizeof out}};
        assert(!resolve(&poll,&out.rules)&&!out.pulse);
        unsigned token=svc->token(LOCAL);
        assert(token&&svc->apply(LOCAL+4,token,1200)&&svc->apply(LOCAL,token+1,1200));
        assert(svc->apply(LOCAL,token,1201)&&!svc->apply(LOCAL,token,1200));
        for(unsigned i=1;i<=7;i++){
            hit_info.settle_id=i;hit_info.part=i==1;
            hit_info.aggregate=i==2;hit_info.attribution=i==3?2:1;
            hit_info.is_local=i!=4;hit_info.hp_loss=i*10;
            if(i!=5)vital_settle(NULL,&api,&api);
            vital_settle(NULL,&api,NULL);
            vital_settle(NULL,&api,NULL);
        }
        /* First broken hit wins. All four accepted motions count, including
           the unmatched AFTER, which cannot contribute to drain. */
        assert(!resolve(&poll,&out.rules)&&out.pulse==10);
        assert(!resolve(&poll,&out.rules)&&!out.pulse);
        assert(!svc->apply(LOCAL,token,0)&&!current->clock.blight);
        assert(current->clock.pulse==((36u<<16)|60));
        assert(vital_pulse(0xffff0000,20,1,0x10000)==0xffff0000);
        assert(svc->header.size>=sizeof *svc&&svc->inflict(LOCAL,token,1200));
        SbRequest contact=poll;contact.phase=SB_BLIGHT_CONTACT;contact.flags=TARGET;
        poll.flags=SB_BLIGHT_DETAIL;
        unsigned saved_weapon=current->gear.piece[0].series;
        current->gear.piece[0].series=481;
        quest_id=12000133;local_area=1;luna_id=181;
        assert(!resolve(&poll,&out.rules)&&out.pulse==SB_SILVER_SLICERS);
        assert(resolve(&contact,&out.rules)); /* off by default */
        current->luna_challenge=1;quest_id=704;assert(resolve(&contact,&out.rules));
        quest_id=12000133;luna_id=180;assert(resolve(&contact,&out.rules));
        luna_id=181;luna_hp=0;assert(resolve(&contact,&out.rules));
        luna_hp=100;contact.flags=TARGET+4;assert(resolve(&contact,&out.rules));
        contact.flags=TARGET;assert(!resolve(&contact,&out.rules)&&out.pulse==1200);
        assert(svc->apply(LOCAL,token,1)&&svc->apply(LOCAL,token,0));
        assert(!resolve(&poll,&out.rules)&&out.pulse==(SB_LUNA_CHALLENGE|SB_SILVER_SLICERS|(1200u<<16)));
        /* GU already applied its defense, wake or paralysis modifier.
           Replay observed packet -> HP loss pairs on a broken part.
           Neither drain may reconstruct the packet or count AFTER twice. */
        static const unsigned pairs[][2]={
            {14,23},{34,68}, /* waking hits at 0.85 and 1.00 */
            {34,37},         /* paralysis at 1.00 */
            {9,4},{20,7},    /* overkill */
            {19,0}           /* corpse */
        };
        current->clock.pulse=0;
        for(unsigned k=0;k<sizeof pairs/sizeof pairs[0];k++){
            hit_info.settle_id=20+k;
            hit_info.part=0;
            hit_info.damage=pairs[k][0];
            hit_info.hp_loss=pairs[k][1];
            hit_info.positive=hit_info.hp_loss>0;
            vital_settle(NULL,&api,&api);
            vital_settle(NULL,&api,NULL);
            vital_settle(NULL,&api,NULL);
            assert(!resolve(&poll,&out.rules)&&(out.pulse&65535u)==pairs[k][1]);
            assert(!resolve(&poll,&out.rules)&&!(out.pulse&65535u));
            assert((current->clock.pulse&65535u)==pairs[k][1]);
            current->clock.pulse=0;
        }
        /* A late cure must not revoke an attributed earlier hit. A
           late application must not convert a prior hit into drain. */
        hit_info.settle_id=30;hit_info.hp_loss=7;hit_info.positive=1;
        vital_settle(NULL,&api,&api);
        assert(!svc->inflict(LOCAL,token,0));
        vital_settle(NULL,&api,NULL);
        assert(!resolve(&poll,&out.rules)&&(out.pulse&65535u)==7);
        hit_info.settle_id=31;
        vital_settle(NULL,&api,&api);
        assert(!svc->inflict(LOCAL,token,1200));
        vital_settle(NULL,&api,NULL);
        assert(!resolve(&poll,&out.rules)&&!(out.pulse&65535u));
        /* Without Blood Rite or any other settlement skill, a cure
           must still preserve the matching hit, but not another one. */
        {
            Stats saved_stats=current->stats;
            memset(current->stats.level,0,sizeof current->stats.level);
            hit_info.settle_id=32;hit_info.hp_loss=7;
            vital_settle(NULL,&api,&api);
            assert(!svc->inflict(LOCAL,token,0));
            hit_info.settle_id=33;
            vital_settle(NULL,&api,NULL);
            assert(!resolve(&poll,&out.rules)&&!(out.pulse&65535u));
            hit_info.settle_id=32;
            vital_settle(NULL,&api,NULL);
            assert(!resolve(&poll,&out.rules)&&(out.pulse&65535u)==7);
            vital_settle(NULL,&api,NULL);
            assert(!resolve(&poll,&out.rules)&&!(out.pulse&65535u));
            assert(!svc->inflict(LOCAL,token,1200));
            current->stats=saved_stats;
        }
        SbRequest ease=poll;ease.phase=SB_BLIGHT_RELIEF;ease.flags=0;
        current->stats.level[142]=2;assert(resolve(&ease,&out.rules));
        current->stats.level[142]=3;
        assert(!resolve(&ease,&out.rules)&&out.pulse==960&&current->clock.blight_full);
        assert(!svc->inflict(LOCAL,token,1200));
        current->stats.level[142]=0;current->stats.level[116]=1;
        condition_tick(current);assert(current->clock.blight==1200); /* paused */
        step_bits=0x3f800000;
        condition_tick(current);assert(current->clock.blight==1199);
        assert(!svc->inflict(LOCAL,token,2));condition_tick(current);condition_tick(current);
        assert(!current->clock.blight&&!current->clock.blight_full&&current->clock.recovery==1800);
        current->stats.level[116]=0;
        assert(!svc->inflict(LOCAL,token,1200)&&!svc->inflict(LOCAL,token,0));
        local_area=255;condition_tick(current);
        assert(!svc->token(LOCAL)&&svc->inflict(LOCAL,token,1200));
        current->gear.piece[0].series=saved_weapon;
        current->luna_challenge=step_bits=local_area=quest_id=0;luna_id=2;
        current->clock=original;current->stats.level[112]=0;
    }
    for(unsigned id=211;id<=214;id++){
        if(id==212)continue;
        inputs[1]=id;native_edge=1u<<(id%32);
        current->stats.level[58]=3;current->stats.level[59]=id==214?2:3;
        current->vital=0;mock_value=0;skill_answer(NULL,host,NULL);assert(mock_value);
        current->vital=1;mock_value=1;skill_answer(NULL,host,NULL);assert(!mock_value);
        mock_value=0;skill_answer(NULL,host,NULL);assert(!mock_value);
    }
    current->vital=0;
    for(unsigned id=85;id<=89;id+=4){
        inputs[1]=id;native_edge=1u<<(id%32);mock_value=1;
        skill_answer(NULL,host,NULL);assert(!mock_value);
        native_edge=0;mock_value=1;
        skill_answer(NULL,host,NULL);assert(mock_value);
        mock_value=0;skill_answer(NULL,host,NULL);assert(!mock_value);
    }
    RmHostApi api=*host;api.call_next=gauge_call;api.call_set_arg=set_arg;
    inputs[0]=LOCAL;inputs[1]=100;
    edge_change(NULL,&api,NULL);assert(!current->clock.polish);
    edge_scope=(EdgeScope){.owner=current};
    for(unsigned rank=1;rank<=3;rank++){
        current->stats.level[25]=rank;
        inputs[1]=100;edge_change(NULL,&api,NULL);
        assert(current->clock.polish==1800*rank);
        advance_clock(&current->clock,0,1);
        for(unsigned i=0;i<rank*1800-1;i++)advance_clock(&current->clock,1,1);
        assert(current->clock.polish==1);
        advance_clock(&current->clock,1,1);assert(!current->clock.polish);
    }
    edge_scope=(EdgeScope){current,HIT,TARGET,PART};
    current->stats.level[142]=3;current->clock.heaven=1;
    inputs[1]=0u-2;edge_change(NULL,&api,NULL);assert(!inputs[1]);
    current->clock.heaven=0;current->stats.level[142]=0;
    current->clock.seed=2;peer_edge=268;
    inputs[1]=0u-2;edge_change(NULL,&api,NULL);assert(inputs[1]==0u-2&&current->clock.seed==2);
    peer_edge=0;current->clock.polish=1;
    inputs[0]=LOCAL+4;edge_change(NULL,&api,NULL);assert(inputs[1]==0u-2);
    inputs[0]=LOCAL;edge_change(NULL,&api,NULL);assert(!inputs[1]&&current->clock.seed==2);
    inputs[1]=15;edge_change(NULL,&api,NULL);assert(inputs[1]==15&&current->clock.polish==1);
    edge_scope=(EdgeScope){0};inputs[1]=0u-1;edge_change(NULL,&api,NULL);assert(inputs[1]==0u-1);
    *current=saved;inputs[0]=PLAYER+4;
}
static void output_tests(void){
    const Stats saved=current->stats;
    unsigned ramp=current->ramp;
    current->stats=(Stats){0};current->ramp=ELEMBANE;
    current->stats.level[11]=3;current->stats.level[130]=3;
    inputs[1]=HIT;inputs[2]=TARGET;inputs[3]=PART;inputs[5]=LOCAL;
    inputs[6]=RAW;inputs[7]=ELEMENT;
    raw_out=0.5f;element_out=0.75f;
    local_affinity=50;hit_flags=0x80;hit_seed=49;
    melee_outputs(NULL,host,0);
    assert(raw_out==0.5f&&element_out>1.1405f&&element_out<1.1408f);
    element_out=1;hit_seed=50;melee_outputs(NULL,host,0);
    assert(element_out>1.3224f&&element_out<1.3226f);
    /* A virtual GU Critical Element still supplied by a peer owns that
     * effect, even though the normal local equipment bit is suppressed. */
    element_out=1;hit_seed=10;peer_crit=1;melee_outputs(NULL,host,0);
    assert(element_out>1.3224f&&element_out<1.3226f);peer_crit=0;
    hit_flags=4;element_out=1;melee_outputs(NULL,host,0);assert(element_out==1);
    hit_flags=0x200;melee_outputs(NULL,host,0); /* ice zone 10 */
    assert(element_out>1.1499f&&element_out<1.1501f);
    current->ramp=ANTI_WYVERN;hit_flags=0x80;element_out=1;
    inputs[5]=LOCAL+4;melee_outputs(NULL,host,0);assert(raw_out==0.5f&&element_out==1);
    inputs[5]=LOCAL;melee_outputs(NULL,host,0);
    assert(raw_out==0.525f&&element_out>1.3224f&&element_out<1.3226f);
    current->stats=(Stats){0};current->ramp=0;
    element_out=1.20f;raw_out=1.39f;melee_outputs(NULL,host,1);
    assert(element_out==1.25f&&raw_out==1.39f);
    current->stats.level[136]=3;
    raw_out=.5f;hit_flags=2;melee_outputs(NULL,host,0);
    assert(raw_out==.6f&&element_out==1.25f);
    raw_out=.5f;hit_flags=0;melee_outputs(NULL,host,0);assert(raw_out==.5f);
    hit_flags=8;melee_outputs(NULL,host,0);assert(raw_out==.5f);
    hit_flags=0x80;melee_outputs(NULL,host,0);assert(raw_out==.5f);
    current->ramp=ANTI_WYVERN;hit_flags=0x20000;
    inputs[5]=LOCAL+4;melee_outputs(NULL,host,0);assert(raw_out==.5f);
    inputs[5]=LOCAL;melee_outputs(NULL,host,0);assert(raw_out>.6299f&&raw_out<.6301f);
    current->stats=saved;current->ramp=ramp;
    inputs[1]=148;mock_value=1;skill_answer(NULL,host,NULL);assert(!mock_value);
    inputs[1]=149;mock_value=1;skill_answer(NULL,host,NULL);assert(!mock_value);
    inputs[1]=0;
}
static void hit_tests(void){
    unsigned ramp=current->ramp;
    current->ramp=DAORA;
    inputs[1]=HIT;inputs[2]=1;inputs[3]=2;inputs[4]=LOCAL;inputs[5]=FACTOR;
    local_affinity=40;
    current->stats.level[10]=3;current->clock.full=180;
    assert(base_value(1,0)==10); /* no cached +30, even when active */
    inputs[1]=HIT;expected_affinity=70;
    critical(NULL,host,NULL);assert(local_affinity==40);
    expected_affinity=75;critical(NULL,host,NULL);assert(local_affinity==40);
    current->clock=(CombatClock){0};current->stats.level[10]=0;
    for(int i=0;i<6;i++){
        expected_affinity=i==0?40:i<5?45:55;
        critical(NULL,host,NULL);
        assert(local_affinity==40);
    }
    peer_override=1;critical(NULL,host,NULL);assert(local_affinity==97);
    peer_override=0;inputs[4]=LOCAL+4;
    expected_affinity=97;current->clock.chain=1;
    critical(NULL,host,NULL);assert(current->clock.chain==1);
    current->ramp=BRUTAL;inputs[4]=LOCAL;
    unsigned changed=0;
    for(unsigned i=0;i<100;i++){
        roll_factor=0x3f400000;critical(NULL,host,NULL);
        assert(roll_factor==0x3f400000||roll_factor==0x3fc00000);
        changed+=roll_factor==0x3fc00000;
    }
    assert(changed>0&&changed<100);
    roll_factor=0x3fa00000;critical(NULL,host,NULL);assert(roll_factor==0x3fa00000);
    roll_factor=0x3f000000;critical(NULL,host,NULL);assert(roll_factor==0x3f000000);
    current->ramp=ramp;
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
    assert(owns_body(current));resentment_tests();gauge_tests();edge_tests();output_tests();hit_tests();
    assert(base_value(0,90)==332&&base_value(1,0)==10);
    /* 40 x 1.10 x 1.15 = 50.6 before the four fixed points. */
    assert(current->stats.base[5]==((4u<<24)|506000));
    assert(base_value(3,0)==4&&base_value(5,0)==54);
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
    current->clock.polish=42;
    request(SB_REPORT,STYLE_FLAGS);assert(base_value(0,90)==90&&!current->clock.hits&&!current->clock.polish);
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
    peer_version="1.0.0";
    current->frozen.level[SB_BERSERK]=1;
    report_book(1,OWNER_FLAGS,SB_SCROLLS_TAG);assert(current->berserk_pool);
    assert(has_marker);
    request(SB_TOWN,STYLE_FLAGS);assert(!active_body(current)&&!current->berserk_pool);
    assert(!has_marker);peer_version=NULL;
    assert(base_value(0,90)==90);
    memset(disk,0,sizeof disk);plan_start(0);
}
int main(void){
    static RmHostApi mock={.log=quiet,.guest_read_u32=word_read,.guest_read_bytes=read_mem,
        .guest_call=get_player,.call_result=rm_original,.call_set_result=replace,.call_arg=param,
        .data_read=read_file,.data_exists=exists,.data_write=save_file,.asset_free=free};
    mock.guest_write_bytes=hit_write;mock.call_next=roll_next;
    mock.mod_loaded=mod_loaded;mock.mod_version=mod_version;
    mock.shared_exists=marked;mock.shared_set=mark;mock.shared_delete=unmark;
    host=&mock;
    has_marker=1;reset_owner();assert(!has_marker&&deletes==1);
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
    hitzone_tests();passive_tests();conditional_tests(wind);battle(wind);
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
    /* Reference sets never take a personal slot, including on failed writes. */
    m.file.mask=255;
    for(unsigned j=0;j<8;j++)m.file.sets[j]=wind;
    PlanFile original=m.file;
    /* The optional challenge belongs to the current hunter in town.
       A stale modal, a read-only viewer or an arriving quest cannot
       mutate a session flag or any byte of a preset. */
    {
        Hunter *prior=current;
        unsigned ready=native_ready;
        Planner saved=planner;
        Hunter local={.connected=1,.active=1,.flags=STYLE_FLAGS,.seen=frame};
        local.profile.slot=original.slot;
        native_ready=1;current=&local;
        planner=m;planner.page=PRESETS;planner.cursor=USER_SETS;
        for(unsigned test=0;test<6;test++){
            planner.readonly=test==0;
            local.in_quest=test==1;
            local.profile.slot=original.slot+(test==2);
            local.seen=frame-(test==3?8u:0u);
            plan_input(&planner,OPEN);assert(planner.confirm==4);
            plan_input(&planner,ACCEPT);assert(!planner.confirm);
            assert(local.luna_challenge==(test==4));
            assert(planner.luna_challenge==local.luna_challenge);
            assert(!memcmp(&original,&planner.file,sizeof original));
        }
        planner=saved;native_ready=ready;current=prior;
    }
    for(unsigned j=0;j<3;j++){
        m.page=PRESETS;m.cursor=0;plan_input(&m,RIGHT);
        for(unsigned k=0;k<j;k++)plan_input(&m,DOWN);
        assert(m.cursor==USER_SETS+j);
        plan_input(&m,ALT);assert(!m.confirm);
        plan_input(&m,OPEN);assert(m.confirm==4);
        plan_input(&m,CANCEL);assert(!m.confirm&&!memcmp(&m.file,&original,sizeof original));
        plan_input(&m,ZR);assert(m.page==SUMMARY);
        Plan preview=plan_preview(&m);assert(legal_plan(&preview));
        Stats st;plan_stats(&preview,&st);
        assert(st.amount[0]==52&&st.level[81]==3&&st.level[112]==3&&st.level[58]==3);
        assert(st.level[144]==(j?2:3)&&st.level[137]==(j==1?2:0)&&st.level[145]==(j==1?3:0));
        assert(st.level[141]==(j==2?3:0)&&st.level[114]==(j==2?3:0));
        plan_input(&m,CANCEL);plan_input(&m,ACCEPT);assert(m.confirm==3);
        plan_input(&m,CANCEL);assert(!memcmp(&m.file,&original,sizeof original));
        fail=1;plan_input(&m,ACCEPT);plan_input(&m,ACCEPT);fail=0;
        assert(m.notice==2&&!memcmp(&m.file,&original,sizeof original));
        plan_input(&m,ACCEPT);plan_input(&m,ACCEPT);
        assert(m.page==PART_LIST&&m.file.mask==255&&!memcmp(m.file.sets,original.sets,sizeof original.sets));
        assert(!memcmp(&preview,&m.file.live,sizeof preview));
        original=m.file;
    }
    disk[0]=backup;
    disk[1].check++;
    plan_start(0);assert(planner.file.revision==1&&planner.file.live.ramp);
    disk[0].check++;
    plan_start(0);assert(planner.readonly);
    puts("PASS poison slots, client extensions, status buildup, per-hand skills, raw-only boost, blade bands, rollback, ownership, purple correction, edge savings, polish, peer isolation, hit zones, elemental crit, species, conditions, rampage rolls, ownership loss, quest isolation, local stats, village restoration, catalog, jewel restrictions, caps, preview, write failure and recovery");
}
