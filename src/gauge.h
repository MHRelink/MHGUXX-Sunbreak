#pragma once
/* Per-departure bands. Takumi[0] continues the last nonempty band,
 * later entries unlock successive colours. Values are lengths. */
static BladeGauge make_gauge(const int *length,const int *extension,unsigned level){
    BladeGauge g={0};
    if(level>5)return g;
    unsigned top=0;
    for(unsigned i=0;i<7;i++){
        if((unsigned)length[i]>400-g.cap)return (BladeGauge){0};
        if(length[i])top=i;
        g.ends[i]=g.cap+=length[i];
    }
    if(!g.cap)return g;
    unsigned left=level*10;
    for(unsigned i=0;i<4&&top+i<7&&left;i++){
        if((unsigned)extension[i]>400)return (BladeGauge){0};
        unsigned add=(unsigned)extension[i];
        if(add>left)add=left;
        if(add>400-g.cap)add=400-g.cap;
        for(unsigned j=top+i;j<7;j++)g.ends[j]+=add;
        g.cap+=add;left-=add;
    }
    return g;
}
static unsigned blade_band(const BladeGauge *g,unsigned value){
    for(unsigned i=0;i<7;i++)if(value<=g->ends[i])return i;
    return 0;
}
static int place_gauge(Addr a,unsigned now,unsigned cap,unsigned colour){
    unsigned pair[]={now,cap};
    unsigned old=read_word(a+0x13f0);
    if(host->guest_write_bytes(host,a+0x13f0,&colour,4))return 0;
    if(!host->guest_write_bytes(host,a+0x2774,pair,8))return 1;
    host->guest_write_bytes(host,a+0x13f0,&old,4);
    return 0;
}
static void bind_gauge(Hunter *h){
    if(!h||!h->gauge.cap||h->gauge.actor||!owns_body(h))return;
    BladeGauge *g=&h->gauge;
    Addr a=h->actor;
    unsigned cap=read_word(a+0x2778),now=read_word(a+0x2774),old=read_word(a+0x13f0);
    if(!cap||cap>450||now>cap||old>6)return;
    unsigned lost=cap-now,v=lost<g->cap?g->cap-lost:0;
    if(!place_gauge(a,v,g->cap,blade_band(g,v)))return;
    g->actor=a;g->native_max=cap;g->native_now=now;g->native_colour=old;g->seen=v;
    log_line("blade GU=%u/%u active=%u/%u colour=%u craft=%u",now,cap,v,g->cap,blade_band(g,v),h->stats.level[22]);
}
static void unbind_gauge(Hunter *h){
    BladeGauge *g=&h->gauge;
    Addr a=g->actor;
    if(!a)return;
    g->actor=0;
    if(!correct_slot(h->profile.slot)||local_actor(h->subject)!=a||
       read_byte(h->subject+1236)!=SB_DB||read_word(a+0x2778)!=g->cap)return;
    unsigned now=read_word(a+0x2774);
    if(now>g->cap||read_word(a+0x13f0)!=blade_band(g,now))return;
    int value=(int)g->native_now+(int)now-(int)g->seen;
    unsigned v=value<0?0:(unsigned)value>g->native_max?g->native_max:(unsigned)value;
    unsigned c=g->native_colour;
    unsigned args[]={a,v};
    if(v!=g->native_now&&host->guest_call(host,base+GAUGE_COLOUR,args,2,&c))return;
    if(c<=6&&place_gauge(a,v,g->native_max,c))
        log_line("blade released GU=%u/%u colour=%u",v,g->native_max,c);
}
static int live_gauge(const Hunter *h,Addr a){
    return active_body(h)&&a&&h->actor==a&&h->gauge.actor==a&&read_word(a+0x2778)==h->gauge.cap;
}
static void gauge_colour(RmCallHandle *call,const RmHostApi *api,void *user){
    (void)user;
    Addr a,n;
    Hunter *h=current;
    if(!api->call_arg(api,call,0,&a)&&live_gauge(h,a)&&owns_body(h)&&
       !api->call_arg(api,call,1,&n)&&n<=h->gauge.cap)
        api->call_set_result(api,call,blade_band(&h->gauge,n));
}
