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
int main(void){
    static RmHostApi mock={.log=quiet,.data_read=read_file,.data_exists=exists,.data_write=save_file,.asset_free=free};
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
    puts("PASS catalog, jewel restrictions, caps, preview, write failure and recovery");
}
