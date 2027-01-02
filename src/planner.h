/* Committed village loadouts. All indices below are private to this catalog.
 * No pointers, host handles or GU equipment identifiers enter the file. */
#pragma once
typedef struct {
    uint16_t id;
    Name name;
    uint8_t part,holes[3],size,special,db,sex,level;
    int attack,affinity,defense,resist[5],element[4],sharp[7],takumi[4],limits[4],effect;
    Grant skills[5];
} Entry;
#include "endgame.inc"
#ifndef PLAN_TAKUMI
#error "Regenerate the private catalog with tools/graduation.py for Handicraft bands"
#endif
enum { ITEM_COUNT=sizeof items/sizeof *items, FLOWER=7, NORMAL=8, RAMP=9,
       PART_LIST=0, ITEM_LIST, SOCKET_LIST, GEM_LIST, SUMMARY, PRESETS };
_Static_assert(ITEM_COUNT<65535,"index range");
typedef struct {
    unsigned tag,slot,revision,version;
    Plan live,sets[8];
    unsigned mask,check;
} PlanFile;
typedef struct {
    PlanFile file;
    unsigned page,part,cursor,hole,count,offset,back,notice,readonly,rank,filter,sorted,confirm;
    unsigned luna_challenge; /* session option, never part of PlanFile */
    uint16_t choices[ITEM_COUNT];
} Planner;
static Planner planner;
static unsigned room(const Plan *p,unsigned i,unsigned j){
    if(i>=7||j>=4)return 0;
    const Entry *e=items+p->part[i];
    return j==3?(i?0:e->special):e->holes[j];
}
static int fit(unsigned k,unsigned size,int special){
    return !k||(k<ITEM_COUNT&&items[k].part==(special?RAMP:NORMAL)&&
        items[k].size<=size&&(!special||items[k].db));
}
static int legal_plan(const Plan *p){
    unsigned sex=2;
    for(unsigned i=0;i<8;i++){
        unsigned k=p->part[i];
        if(k>=ITEM_COUNT||(!k&&!i)||(k&&items[k].part!=i))return 0;
        if(k&&i&&i<=5&&items[k].sex!=2){
            if(sex!=2&&sex!=items[k].sex)return 0;
            sex=items[k].sex;
        }
        if(i<7)for(unsigned j=0;j<3;j++)if(!fit(p->gem[i][j],room(p,i,j),0))return 0;
    }
    return fit(p->ramp,room(p,0,3),1);
}
/* Page two is immutable. Only translated catalog indices can reach
 * live, never the source IDs or extra rows in the eight-slot save. */
enum { USER_SETS=8, PRIMORDIAL_SETS=3, TOTAL_SETS=USER_SETS+PRIMORDIAL_SETS };
static uint16_t catalog_index(unsigned part,unsigned id){
    if(!id)return 0;
    for(unsigned i=1;i<ITEM_COUNT;i++)
        if(items[i].part==part&&items[i].id==id)return (uint16_t)i;
    return 0;
}
static int primordial(unsigned row,Plan *out){
    static const Plan ids[PRIMORDIAL_SETS]={
        {{481,502,502,502,502,502,1,12},
         {{139,145,167},{167,168},{168,168,58},{6,174,8},{11,244,8},{244,244},{8,17}},2},
        {{481,502,501,502,494,502,137,12},
         {{139,145,253},{217,7},{8,17,244},{167,167,58},{8,244,244},{174,11},{8,0}},2},
        {{481,499,499,502,499,502,114,12},
         {{145,8,8},{253,137},{217,7},{258,242,58},{1,17,17},{174,11},{8,17}},2}
    };
    if(row>=PRIMORDIAL_SETS)return 0;
    const Plan *src=ids+row;
    Plan p={0};
    for(unsigned i=0;i<8;i++){
        p.part[i]=catalog_index(i,src->part[i]);
        if(!p.part[i])return 0;
        if(i==7)continue;
        for(unsigned j=0;j<3;j++){
            unsigned id=src->gem[i][j];
            p.gem[i][j]=catalog_index(NORMAL,id);
            if(id&&!p.gem[i][j])return 0;
        }
    }
    p.ramp=catalog_index(RAMP,src->ramp);
    if(!p.ramp||!legal_plan(&p))return 0;
    *out=p;
    return 1;
}
static void plan_path(char *dst,unsigned slot,unsigned side){
    snprintf(dst,32,"plan_%u_%c.bin",slot,side?'b':'a');
}
static void plan_start(unsigned slot){
    planner=(Planner){0};
    PlanFile *p=&planner.file;
    if(current&&current->profile.slot==slot)planner.luna_challenge=current->luna_challenge;
    p->tag=0x31504253;p->slot=slot;p->version=PLAN_VERSION;
    p->live.part[0]=1;
    unsigned exists=0;
    for(unsigned i=0;i<2;i++){
        char path[32];plan_path(path,slot,i);
        if(!host->data_exists(host,path))continue;
        exists++;
        void *buf=NULL;int len=0;
        if(host->data_read(host,path,&buf,&len,4096)||!buf){planner.readonly=1;continue;}
        PlanFile v={0};
        if(len==sizeof v)memcpy(&v,buf,sizeof v);
        host->asset_free(buf);
        if(len>(int)sizeof v){planner.readonly=1;continue;}
        if(len!=sizeof v||v.check!=DIGEST(v))continue;
        if(v.tag!=p->tag||v.version!=p->version||v.slot!=slot){
            planner.readonly=1;continue;
        }
        if(!v.revision||((v.revision-1)&1)!=i||v.mask>255||!legal_plan(&v.live))continue;
        unsigned good=1;
        for(unsigned j=0;j<8;j++)if((v.mask>>j&1)&&!legal_plan(v.sets+j))good=0;
        if(good&&v.revision>p->revision)*p=v;
    }
    planner.readonly|=exists&&!p->revision;
    log_line("planner slot=%u rev=%u readonly=%u items=%u",slot,p->revision,planner.readonly,(unsigned)ITEM_COUNT-1);
}
static void plan_save(Planner *m,PlanFile next){
    if(m->readonly||next.revision==UINT32_MAX||!legal_plan(&next.live)){
        m->notice=2;return;
    }
    char path[32];plan_path(path,next.slot,next.revision&1);
    next.revision++;
    next.check=DIGEST(next);
    if(host->data_write(host,path,&next,sizeof next)){m->notice=2;return;}
    m->file=next;m->notice=1;
    log_line("plan saved slot=%u rev=%u weapon=%u sets=%02x",next.slot,next.revision,
             items[next.live.part[0]].id,next.mask);
}
static void change_piece(Plan *p,unsigned i,unsigned k){
    p->part[i]=(uint16_t)k;
    if(i<7)for(unsigned j=0;j<3;j++)
        if(!fit(p->gem[i][j],room(p,i,j),0))p->gem[i][j]=0;
    if(!i&&!fit(p->ramp,room(p,0,3),1))p->ramp=0;
}
static unsigned plan_key(const Planner *m){return m->choices[m->cursor];}
static uint16_t *gem_ref(Plan *p,unsigned part,unsigned hole){
    return hole==3?&p->ramp:&p->gem[part][hole];
}
static Plan plan_preview(const Planner *m){
    Plan p=m->file.live;
    unsigned page=m->page==SUMMARY?m->back:m->page;
    if(page==ITEM_LIST)change_piece(&p,m->part,plan_key(m));
    if(page==GEM_LIST)*gem_ref(&p,m->part,m->hole)=(uint16_t)plan_key(m);
    if(page==PRESETS&&m->confirm!=1){
        if(m->cursor>=USER_SETS)primordial(m->cursor-USER_SETS,&p);
        else if(m->file.mask>>m->cursor&1)p=m->file.sets[m->cursor];
    }
    return p;
}
static int plan_score(unsigned k){
    const Entry *e=items+k;
    if(!k)return 100000;
    if(e->part==0)return e->attack;
    if(e->part==6)return e->skills[0].level;
    if(e->part==7)return e->limits[0];
    return e->defense;
}
static void plan_list(Planner *m,unsigned page){
    Plan p=m->file.live;
    m->count=m->cursor=0;m->page=page;
    unsigned selected=0;
    if(page==SOCKET_LIST){
        for(unsigned j=0;j<4;j++)if(room(&p,m->part,j))m->choices[m->count++]=(uint16_t)j;
        selected=m->hole;
    }else{
        unsigned hole=m->hole;
        if(page==GEM_LIST||m->part)m->choices[m->count++]=0;
        for(unsigned k=1;k<ITEM_COUNT;k++){
            if(page==ITEM_LIST){
                if(items[k].part!=m->part)continue;
                Plan candidate=p;change_piece(&candidate,m->part,k);
                if(!legal_plan(&candidate))continue;
            }else if(!fit(k,room(&p,m->part,hole),hole==3))continue;
            if(page==GEM_LIST&&m->filter&&items[k].size!=m->filter)continue;
            unsigned pos=m->count++;
            if(page==ITEM_LIST&&m->sorted){
                while(pos&&plan_score(m->choices[pos-1])<plan_score(k)){
                    m->choices[pos]=m->choices[pos-1];pos--;
                }
            }
            m->choices[pos]=(uint16_t)k;
        }
        selected=page==ITEM_LIST?p.part[m->part]:*gem_ref(&p,m->part,hole);
    }
    if(!m->count){m->page=PART_LIST;m->notice=3;return;}
    for(unsigned i=0;i<m->count;i++)if(m->choices[i]==selected)m->cursor=i;
}
static void plan_stats(const Plan *p,Stats *s);
static int summary_input(Planner *m,unsigned keys){
    if(keys&OPEN){m->page=m->back;return 2;}
    Plan p=plan_preview(m);
    Stats stats;unsigned ids[SKILLS];
    plan_stats(&p,&stats);
    unsigned n=collect_skills(&stats,ids);
    if(!n)return 3;
    unsigned id=ids[m->offset],cap=planSkills[id].cap;
    if(keys&(UP|DOWN|ZL|ZR)){
        if(keys&UP)m->offset=(m->offset+n-1)%n;
        else if(keys&DOWN)m->offset=(m->offset+1)%n;
        else{
            unsigned pages=(n+11)/12;
            m->offset=((m->offset/12+(keys&ZL?pages-1:1))%pages)*12;
        }
        m->rank=0;
    }else if(keys&(LEFT|RIGHT|L|R)){
        unsigned v=m->rank?m->rank:stats.level[id];
        m->rank=keys&(LEFT|L)?(v>1?v-1:cap):(v==cap?1:v+1);
    }else if(keys&ACCEPT)m->rank=0;
    return 3;
}

/* Disjoint from the editable village controller, including simultaneous
 * button presses. No file access or guest pointers in the reader. */
static Planner observer;
static void observe_hunt(Planner *m,const Hunter *h,unsigned equipment){
    *m=(Planner){.readonly=1,.file={.live=h->hunt_plan,.revision=h->frozen.revision},
                 .page=equipment?SOCKET_LIST:PART_LIST};
}
static int observe_input(Planner *m,unsigned keys){
    if(keys&CANCEL){
        if(m->page!=SUMMARY)return -1;
        m->page=m->back;return 2;
    }
    if(keys&ALT)return -2;
    if(m->page==SUMMARY)return summary_input(m,keys);
    if(keys&ACCEPT){
        m->back=m->page;m->page=SUMMARY;m->offset=m->rank=0;return 1;
    }
    if(keys&(OPEN|L|R|LEFT|RIGHT|ZL|ZR)){
        m->page=m->page==PART_LIST?SOCKET_LIST:PART_LIST;
        return 1;
    }
    if(keys&(UP|DOWN)){
        m->part=(m->part+(keys&UP?7:1))%8;return 3;
    }
    return 0;
}
static int plan_input(Planner *m,unsigned keys){
    unsigned page=m->page;
    m->notice=0;
    if(m->confirm){
        if(keys&CANCEL){m->confirm=0;return 2;}
        if(!(keys&ACCEPT))return 3;
        if(m->confirm==4){
            m->confirm=0;
            if(m!=&planner||m->readonly||!current||current->in_quest||
               current->profile.slot!=m->file.slot||!participating(current))return 2;
            current->luna_challenge=m->luna_challenge=!m->luna_challenge;
            log_line("village slot=%u Lunagaron challenge=%u",m->file.slot,m->luna_challenge);
            return 1;
        }
        PlanFile n=m->file;
        if(m->confirm==3){
            m->confirm=0;
            if(!primordial(m->cursor-USER_SETS,&n.live)){m->notice=5;return 2;}
            plan_save(m,n);
            if(m->notice==1)m->page=PART_LIST;
            return 1;
        }
        if(m->confirm==2){
            n.mask&=~(1u<<m->cursor);
            n.sets[m->cursor]=(Plan){0};
        }else n.sets[m->cursor]=n.live;
        m->confirm=0;plan_save(m,n);return 1;
    }
    if(keys&CANCEL){
        if(!page)return -1;
        if(page==SUMMARY)m->page=m->back;
        else if(page==GEM_LIST)plan_list(m,SOCKET_LIST);
        else m->page=PART_LIST;
        return 2;
    }
    if(page==SUMMARY)return summary_input(m,keys);
    if(page==PRESETS&&m->cursor>=USER_SETS){
        if(keys&OPEN){m->confirm=4;return 1;}
        if(keys&ALT){m->notice=6;return 2;}
        if(keys&ACCEPT){
            Plan candidate;
            if(!primordial(m->cursor-USER_SETS,&candidate)){m->notice=5;return 2;}
            m->confirm=3;return 1;
        }
    }
    if(page==PRESETS&&(keys&OPEN)){
        if(m->file.mask>>m->cursor&1)m->confirm=2;
        else m->notice=4;
        return 1;
    }
    if(page==GEM_LIST&&(keys&ALT)){
        m->filter=(m->filter+1)%(1+room(&m->file.live,m->part,m->hole));
        plan_list(m,GEM_LIST);return 1;
    }
    if(page==ITEM_LIST&&(keys&ALT)){
        m->sorted=!m->sorted;plan_list(m,ITEM_LIST);return 1;
    }
    if((page&&keys&OPEN)||keys&(ZL|ZR)){
        m->rank=m->offset=0;m->back=page;m->page=SUMMARY;return 1;
    }
    if(!page&&(keys&ALT)){m->page=PRESETS;m->cursor=0;return 1;}
    if(!page&&(keys&OPEN)){m->hole=0;plan_list(m,SOCKET_LIST);return 1;}
    if(page==PRESETS&&(keys&ALT)){
        if(m->file.mask>>m->cursor&1){m->confirm=1;return 1;}
        PlanFile n=m->file;n.sets[m->cursor]=n.live;n.mask|=1u<<m->cursor;
        plan_save(m,n);return 1;
    }
    if(keys&ACCEPT){
        if(!page)plan_list(m,ITEM_LIST);
        else if(page==SOCKET_LIST){m->filter=0;m->hole=plan_key(m);plan_list(m,GEM_LIST);}
        else{
            if(page==PRESETS&&!(m->file.mask>>m->cursor&1)){m->notice=4;return 2;}
            PlanFile n=m->file;n.live=plan_preview(m);
            plan_save(m,n);
            if(m->notice==1){
                if(page==GEM_LIST)plan_list(m,SOCKET_LIST);
                else m->page=PART_LIST;
            }
        }
        return 1;
    }
    if(page==ITEM_LIST&&(keys&(L|R))){
        m->part=(m->part+(keys&L?7:1))%8;plan_list(m,page);return 3;
    }
    unsigned n=page==PRESETS?TOTAL_SETS:!page?8:m->count;
    unsigned *pos=page?&m->cursor:&m->part;
    if(n&&(keys&(LEFT|RIGHT|UP|DOWN|L|R))){
        if(n>8&&(keys&(LEFT|RIGHT|L|R))){
            unsigned pages=(n+7)/8;
            *pos=((*pos/8+(keys&(LEFT|L)?pages-1:1))%pages)*8;
        }else *pos=(*pos+(keys&(UP|LEFT|L)?n-1:1))%n;
    }
    return 3;
}
/* Numeric components only. The equipment panel and the frozen combat
 * snapshot use identical arithmetic. Apply once after elemental attack. */
static void blessings(Stats *s){
    unsigned wind=s->level[109],thunder=s->level[110];
    s->resist[4]+=wind>4?4:wind;
    s->resist[2]+=thunder>4?4:thunder;
    for(unsigned i=0;i<2;i++){
        unsigned rank=0,limit=2;
        switch(s->element[i]){
        case 2:case 4:rank=s->level[101];break;
        case 1:case 9:rank=s->level[102];break;
        case 3:case 5:rank=s->level[111];limit=3;break;
        default:continue;
        }
        if(rank>limit)rank=limit;
        unsigned type=s->element[i];
        if(type>=1&&type<=5&&s->hand_base[i]){
            unsigned packed=s->hand_base[i];
            unsigned scaled=(packed&0xffffffu)/100*(100+5*rank);
            /* There is only one wire slot per type. Never compound the
               blessing or send the other hand's value for a mixed pair. */
            unsigned other=1-i;
            int ambiguous=s->element[other]==(int)type&&s->hand_base[other]&&
                          s->hand_base[other]!=packed;
            s->base[type]=ambiguous?0:((packed&0xff000000u)|scaled);
            s->amount[i]=(scaled+1000)/10000+(packed>>24);
        }else s->amount[i]=s->amount[i]*(100+5*(int)rank)/100;
    }
}
static void plan_stats(const Plan *p,Stats *s){
    Gear g={0};Outfit o={0};
    for(unsigned i=0;i<7;i++){
        const Entry *a=items+p->part[i];
        Piece *q=g.piece+i;
        q->power=i?a->defense:a->attack;
        if(!i)q->bonus=a->defense;
        q->affinity=a->affinity;
        for(unsigned j=0;j<5;j++){q->resist[j]=a->resist[j];q->skill[j]=a->skills[j];}
        for(unsigned j=0;j<2;j++){q->element[j]=a->element[j*2];q->amount[j]=a->element[j*2+1];}
        for(unsigned j=0;j<3;j++)memcpy(q->original[j].skill,items[p->gem[i][j]].skills,sizeof q->original[j].skill);
    }
    /* Soul jewels count physical matching pieces before Stormsoul.
     * Do not infer set membership from boosted skill ranks. */
    unsigned soul=items[p->ramp].effect;
    if(soul==IBUSHI||soul==NARWA){
        unsigned count=0;
        for(unsigned i=1;i<=5;i++)
            count+=items[p->part[i]].id==(soul==IBUSHI?336:334);
        if(soul==NARWA)g.piece[0].affinity+=5*count;
        else if(count)g.piece[0].bonus+=5+5*count;
    }
    /* Stormsoul affects distinct native armor skills once per skill.
     * Keep decorations and talismans out of the set bonus. */
    unsigned storm=0;
    for(unsigned i=1;i<=5;i++)for(unsigned j=0;j<5;j++){
        Grant v=g.piece[i].skill[j];
        if(v.id==111)storm+=v.level;
    }
    if(storm>=4){
        unsigned seen[SKILLS]={0};
        for(unsigned i=1;i<=5;i++)for(unsigned j=0;j<5;j++){
            Grant *v=&g.piece[i].skill[j];
            if(v->id&&v->id!=111&&!seen[v->id]++){
                v->level+=storm==4?1:2;
            }
        }
    }
    calculate(&g,&o,s);
    blessings(s);
}

/* gu-levels applies its own weapon multiplier after GU skill queries.
 * Inspect live decorations once at departure. Never edit another mod's
 * return values or infer a multiplier from the final, rounded attack. */
static unsigned chinese(void);
static unsigned dragon_points(Addr info){
    unsigned points=0;
    for(unsigned part=0;part<PARTS;part++){
        Addr row=info+0x18+44*part;
        if(!(half(row+4)&31))continue;
        for(unsigned j=0;j<SOCKETS;j++){
            unsigned id=half(row+10+2*j);
            if(id>=3361&&id<=3370)points+=id-3360;
        }
    }
    return points;
}
static void check_dragon_jewels(Addr info){
    if(!host->mod_loaded||!host->mod_loaded(host,"gu-levels"))return;
    const char *version=host->mod_version?host->mod_version(host,"gu-levels"):NULL;
    if(!version||strcmp(version,"0.9.28"))return;
    unsigned points=dragon_points(info);
    if(!points)return;
    log_line("gu-levels dual blades points=%u, external bonus possible",points);
    if(host->notify)host->notify(host,"Sunbreak",chinese()?
        "GU 装备有双龙珠，秘传倍率可能叠加。":"GU Dual Dragon jewels may add a separate damage bonus.");
}
/* Only committed, validated per-slot selections enter a quest. Ignore the
 * menu cursor, legacy GU conversion and the weapon's private talent rolls. */
static int freeze_plan(Hunter *h,unsigned slot,SbSnapshot *out){
    if(!correct_slot(slot))return 0;
    Addr info=equipped_info();
    if(!info)return 0;
    plan_start(slot);
    const PlanFile *file=&planner.file;
    if(planner.readonly||!file->revision||file->slot!=slot||
       !legal_plan(&file->live)||equipped_info()!=info)return 0;
    const Plan *p=&file->live;
    Stats stats;
    plan_stats(p,&stats);
    if(p->ramp&&items[p->ramp].effect==RAGING)stats.level[HELLION]=1;
    uint8_t levels[SB_LEVELS];for_blades(&stats,levels);
    if(!sb_levels_valid(levels)||stats.attack<1||stats.defense<0)return 0;
    const Entry *blade=items+p->part[0];
    h->gauge=make_gauge(blade->sharp,blade->takumi,stats.level[22]);
    if(!h->gauge.cap)return 0;
    h->hunt_plan=*p;
    h->ramp=items[p->ramp].effect;
    h->clock=(CombatClock){.seed=0x6a09e667u^frame^file->revision};
    h->stats=stats;
    h->subject=info;
    h->gear=(Gear){0};
    h->gear.piece[0].series=items[p->part[0]].id;
    h->gear.piece[0].rank=10;
    out->revision=file->revision;
    check_dragon_jewels(info);
    log_line("plan equipped weapon=%u element=%d/%d second=%d/%d GU attack skill=%d",
             h->gear.piece[0].series,stats.element[0],stats.amount[0],
             stats.element[1],stats.amount[1],native_attack(info));
    return 1;
}
