#pragma once
enum { POISON_ADD=0xa2388, POISON_TICK=0xa2664 };
static Poison *poison_slot(Hunter *h,Addr target,int create){
    Poison *free_slot=NULL;
    for(unsigned i=0;i<8;i++){
        Poison *p=h->clock.poison+i;
        if(p->target==target)return p;
        if(!p->left&&(!p->pending||frame-p->seen>2))free_slot=p;
    }
    return create?free_slot:NULL;
}
/* Keep attribution only until GU drains the pending queue. A Palico or
 * another writer contributing to the same batch makes ownership ambiguous. */
static void poison_contact(Hunter *h,Addr t,Addr hit){
    if(h->stats.level[100]<3||(read_word(hit+72)&0x200302ffu)!=2)return;
    Addr m=read_word(t+5160);
    if(!m||(read_byte(m+24072)&2)||half(t+46576)>=4096)return;
    float rate=actor_float(hit+148);
    unsigned value=half(hit+80);
    if(!value||!(rate>0&&rate<=10))return;
    unsigned points=(unsigned)(rate*value);
    if(!points)points=1;
    Poison *p=poison_slot(h,t,1);
    if(!p)return;
    if(half(m+0x4ca)){
        if(p->target!=t||p->status!=m||p->pending!=half(m+0x4ca)||frame-p->seen>2)return;
        points+=p->pending;
    }
    *p=(Poison){.target=t,.status=m,.pending=points,.seen=frame};
}
static void poison_add(RmCallHandle *call,const RmHostApi *api,void *u){
    (void)u;
    Hunter *h=current;
    unsigned t,n,started;
    if(!active_body(h)||h->stats.level[100]<3||api->call_arg(api,call,0,&t)||!t)return;
    Poison *p=poison_slot(h,t,0);
    if(!p||!p->pending)return;
    unsigned pending=p->pending;
    p->pending=0;
    if(frame-p->seen>2||api->call_arg(api,call,1,&n)||n!=pending||
       api->call_result(api,call,&started)||started!=1||read_word(t+5160)!=p->status||!owns_body(h))return;
    Addr data=gu(0x71078,t,0,0,0);
    Addr table=data?read_word(data+52):0;
    if(!table)return;
    unsigned duration=half(table+6),period=half(table+14);
    if(!period||period>=duration||duration>32767||duration%period)return;
    p->period=period;p->left=duration/period;
    log_line("local poison duration=%u period=%u extra ticks=%u",duration,period,p->left);
}
/* GU has issued this tick. Replay one full interval, keeping its fractional
 * remainder. Never change damage, resistance, the species table or HP. */
static void poison_tick(RmCallHandle *call,const RmHostApi *api,void *u){
    (void)u;
    Hunter *h=current;
    unsigned t;
    if(!active_body(h)||h->stats.level[100]<3||api->call_arg(api,call,0,&t)||!t)return;
    Poison *p=poison_slot(h,t,0);
    if(!p||!p->left)return;
    Addr m=read_word(t+5160);
    if(m!=p->status||!(read_byte(m+24072)&2)){p->left=0;return;}
    float elapsed=actor_float(m+23720);
    if(elapsed<p->period)return;
    if(!(elapsed<2*p->period)||!half(m+23910)||!owns_body(h)){p->left=0;return;}
    elapsed-=p->period;
    if(api->guest_write_bytes(api,m+23720,&elapsed,sizeof elapsed))p->left=0;
    else --p->left;
}
