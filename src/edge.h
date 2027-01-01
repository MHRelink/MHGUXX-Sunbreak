#pragma once
enum { EDGE_CHANGE=0x2ad288, SHARPEN_STEP=0x2d6634 };
/* RM calls are synchronous on the gameplay thread. Scope a cost to the
 * originating contact, not to a frame or the last roll. Hellion charges
 * outside this scope using the amount actually spent by the DB module. */
typedef struct { Hunter *owner; Addr hit,target,part; } EdgeScope;
static EdgeScope edge_scope;
static unsigned saving(unsigned touch,unsigned razor,int crit,unsigned a,unsigned b){
    if(touch>3||razor>3)return 0;
    if(crit&&a<((unsigned[]){0,20,40,80})[touch])return 1;
    return b<((unsigned[]){0,10,25,50})[razor]?2:0;
}
static void edge_melee(RmCallHandle *call,const RmHostApi *api,void *user){
    EdgeScope prev=edge_scope;
    edge_scope=(EdgeScope){0};
    Hunter *h=current;
    Addr a,hit,t,p;
    (void)user;
    if(active_body(h)&&
       !api->call_arg(api,call,5,&a)&&a==h->actor&&owns_body(h)&&
       !api->call_arg(api,call,1,&hit)&&hit&&read_word(hit+12)==a&&!read_byte(hit+16)&&
       (read_word(hit+48)&0x21)==0x20&&
       !api->call_arg(api,call,2,&t)&&t&&!api->call_arg(api,call,3,&p)&&p)
        edge_scope=(EdgeScope){h,hit,t,p};
    int purple=edge_scope.owner&&live_gauge(h,a)&&read_word(a+0x13f0)==6;
    api->call_next(api,call);
    edge_scope=prev;
    melee_outputs(call,api,purple);
}
static void sharpen_step(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    EdgeScope prev=edge_scope;
    edge_scope=(EdgeScope){0};
    Hunter *h=current;
    Addr a;
    int local=active_body(h)&&!api->call_arg(api,call,0,&a)&&a==h->actor&&owns_body(h);
    int entering=local&&h->stats.level[85]&&!read_byte(a+5);
    if(local&&h->stats.level[25])edge_scope.owner=h;
    api->call_next(api,call);
    /* GU mode 1/2/3 jumps to the finish at its own animation
     * markers. Preserve faster meal/peer modes and the original cost. */
    if(entering&&h==current&&owns_body(h)&&read_byte(a+5)==1&&
       half(a+0x2506)==1&&half(a+0x250a)==90){
        unsigned rank=h->stats.level[85],mode=read_byte(a+7);
        if(rank&&rank<=3&&mode<=4){
            uint8_t steps=4-rank;
            if((!mode||steps<mode)&&api->guest_write_bytes(api,a+7,&steps,1))
                log_line("sharpen mode unchanged");
            log_line("sharpen rank=%u mode=%u",rank,read_byte(a+7));
        }
    }
    edge_scope=prev;
}
/* GU also grants Razor Sharp through compound skills. A virtual skill
 * from another RM may survive our equipment bitmap filter. In that case
 * let the native chain own Razor Sharp, including its random draw. */
static int peer_razor(Addr a){
    static const unsigned ids[]={85,268,286,303,278,296};
    for(unsigned i=0;i<sizeof ids/sizeof *ids;i++)
        if(gu(0x2864c4,a,ids[i],0,0))return 1;
    return 0;
}
static void edge_change(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    EdgeScope s=edge_scope;
    Hunter *h=s.owner;
    Addr a=0,delta=0;
    int local=h&&current==h&&!api->call_arg(api,call,0,&a)&&a==h->actor&&
              !api->call_arg(api,call,1,&delta)&&owns_body(h);
    unsigned reason=0;
    if(local&&s.hit&&!(read_word(s.hit+48)&0x08000000)&&(int32_t)delta<0&&read_word(a+0x2774)){
        if(h->clock.heaven&&h->stats.level[142]==3)reason=4;
        else if(h->clock.polish>0)reason=3;
        else{
            int crit=h->stats.level[12]&&will_crit(h,a,s.hit,s.target,s.part);
            unsigned first=crit?next_draw(&h->clock)%100:0;
            unsigned razor=h->stats.level[23];
            if(razor&&peer_razor(a))razor=0;
            unsigned second=razor?next_draw(&h->clock)%100:0;
            reason=saving(h->stats.level[12],razor,crit,first,second);
        }
        if(reason&&api->call_set_arg(api,call,1,0))reason=0;
    }
    edge_scope=(EdgeScope){0};
    api->call_next(api,call);
    edge_scope=s;
    if(!local||current!=h||!active_body(h))return;
    /* Only the completion branch in GU's sharpening action calls the
     * gauge helper. Zero is valid after progressive sharpening hit cap. */
    if(!s.hit&&(int32_t)delta>=0&&h->stats.level[25]<=3){
        h->clock.polish=1800.f*h->stats.level[25];
        log_line("polish seconds=%u",30*h->stats.level[25]);
    }
    if(reason&&!(h->crit_log&(256u<<reason))){
        h->crit_log|=256u<<reason;
        log_line("edge saved source=%u cost=%u",reason,0u-delta);
    }
}
