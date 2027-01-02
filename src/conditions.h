#pragma once
/* State belongs to the validated departure, never to PlanFile or GU. Times
 * use the same 60 Hz actor units as the Dual Blades client. */
static float actor_float(Addr address){
    unsigned raw=read_word(address);
    float v;memcpy(&v,&raw,sizeof v);return v;
}
static void advance_clock(CombatClock *c,float step,int full){
    if(!(step>0&&step<=6))return;
    if(c->polish>0&&(c->polish-=step)<0)c->polish=0;
    if(c->elapsed<72000)c->elapsed+=step;
    if(c->chain>0&&(c->chain-=step)<=0){c->chain=0;c->hits=0;}
    if(c->full<180){
        c->full=full?c->full+step:0;
    }else if(!full&&(c->spent+=step)>=60){
        c->full=c->spent=0;
    }
}
/* Read the same GU timers used by team medicine & evasion modules. An
 * elemental blight occupies two bits. Treat severity changes as one state. */
static unsigned ailments(Addr a){
    unsigned bits=read_word(a+0x2850)&0x3ff;
    unsigned mask=(bits|(bits>>1))&0x155;
    if(signed_half(a+0x288c)>0)mask|=1u<<10;
    if((int8_t)read_byte(a+0x29b8)>0)mask|=1u<<11;
    if(signed_half(a+0x28e0)>0)mask|=1u<<12;
    return mask;
}
static void recovery_tick(CombatClock *c,unsigned mask,float step){
    if(!(step>0&&step<=6))return;
    if(c->recovery>0)c->recovery=c->recovery>step?c->recovery-step:0;
    if(c->ailments&~mask)c->recovery=1800;
    c->ailments=mask;
}
static void condition_tick(Hunter *h){
    if(!active_body(h)||(!h->clock.blight_token&&h->stats.level[100]<3&&!h->clock.polish&&!h->stats.level[10]&&!h->stats.level[116]&&h->ramp!=DAORA&&h->ramp!=GROWTH))return;
    if(!owns_body(h))return;
    Addr a=h->actor;
    if(read_byte(a+0x1054)==255){
        h->clock.blight_token=h->clock.blight_loss=0;
        h->clock.blight_full=h->clock.blight_capable=0;
        h->clock.blight=0;
        h->clock.full=h->clock.spent=h->clock.chain=h->clock.hits=0;
        memset(h->clock.poison,0,sizeof h->clock.poison);
        h->clock.ailments=0;
        return;
    }
    float cap=actor_float(a+0x13e4),now=actor_float(a+0x13e0);
    int alive=signed_half(a+0x13d6)>0&&half(a+0x2506)!=256;
    float step=actor_float(a+0x1c);
    if(!alive)h->clock=(CombatClock){.elapsed=h->clock.elapsed,.seed=h->clock.seed};
    if(h->clock.blight>0&&step>0&&step<=6&&
       (h->clock.blight-=step)<=0){
        h->clock.blight=0;
        h->clock.blight_full=0;
    }
    if(alive&&h->stats.level[116]){
        /* Only a delegated full ailment owns this falling edge. */
        unsigned mask=ailments(a)|(h->clock.blight_full?1u<<13:0);
        unsigned removed=h->clock.ailments&~mask;
        float before=h->clock.recovery;
        recovery_tick(&h->clock,mask,step);
        if(removed&&step>0&&step<=6)
            log_line("coalescence lv=%u cleared=%x ticks=1800",h->stats.level[116],removed);
        if(before>0&&!h->clock.recovery)log_line("coalescence expired");
    }
    unsigned hits=h->clock.hits;
    int protected_before=h->clock.polish>0;
    advance_clock(&h->clock,step,alive&&cap>0&&now>=cap);
    if(protected_before&&!h->clock.polish)log_line("polish expired");
    if(hits&&!h->clock.hits&&!(h->crit_log&128)){
        log_line("Daora chain expired");h->crit_log|=128;
    }
    if(h->clock.full>=180&&h->stats.level[10]&&!(h->crit_log&8)){
        log_line("maximum might affinity +%u",10*h->stats.level[10]);h->crit_log|=8;
    }
}
static unsigned growth_stage(const CombatClock *c){
    return c->elapsed>=72000?4:(unsigned)c->elapsed/18000;
}
static int dragon_active(unsigned rank,int hp,int cap){
    static const int threshold[]={0,50,50,70,70,80};
    return rank&&rank<=5&&hp>0&&hp<=cap&&hp*100<=cap*threshold[rank];
}
/* Each query starts with the immutable planner value. Keep conditional
 * multipliers separate from other attack additions, applied only once. */
static int conditional_value(const Hunter *h,unsigned k,int value,int hp,int cap,int red,unsigned status){
    const Stats *s=&h->stats;
    unsigned stage=h->ramp==GROWTH?growth_stage(&h->clock):0;
    unsigned heart=s->level[103];
    int alive=hp>0&&hp<=cap;
    int dragon=dragon_active(heart,hp,cap);
    unsigned recovered=alive&&h->clock.recovery>0?s->level[116]:0;
    unsigned hero=alive&&hp*100<=cap*35?s->level[91]:0;
    if(k==0){
        int raw=value;
        if(dragon&&heart>=4)raw=raw*(heart==4?105:110)/100;
        raw=raw*(int[]){100,100,105,105,110,130}[hero]/100;
        /* DB keeps the blue pool in live HP and sets the GU red endpoint
         * to HP. A residual red segment during swap still pays only once. */
        if(alive&&(h->berserk_pool||(red>hp&&red<=cap)))raw+=5*s->level[4];
        if(alive&&(dragon||status||h->clock.blight_full))raw+=(int[]){0,5,10,20}[s->level[5]];
        return raw+(int[]){0,12,15,18}[recovered]+(int[]){0,5,10,20,40}[stage];
    }
    if(k==7)return value+(int[]){0,50,50,100,100,0}[hero]+(int[]){0,20,40,60,100}[stage];
    if((k==5||k==6)&&value>0&&recovered){
        int type=s->element[k-5];
        if(type>=1&&type<=5)value+=1+recovered;
        else if(type>=6&&type<=9)value=value*(100+5*recovered)/100;
    }
    if(!dragon)return value;
    if(k>=8)return heart==1?30:50;
    if(k>=3&&k<=6){
        if(s->element[(k-3)%2]!=5)return 0;
        if(k>=5&&h->ramp==VALSTRAX)return value*120/100;
    }
    return value;
}
static unsigned daora_bonus(const CombatClock *c){
    return c->hits>=5?15:c->hits?5:0;
}
/* GU can cache its character sheet while idle. Keep these bonuses out
 * of GET_BASE entirely and add them once to the eligible physical roll. */
static unsigned roll_bonus(const Hunter *h){
    unsigned might=h->clock.full>=180?10*h->stats.level[10]:0;
    return might+(h->ramp==DAORA?daora_bonus(&h->clock):0);
}
static void daora_contact(CombatClock *c){
    if(c->hits<5)c->hits++;
    c->chain=180;
}
static unsigned next_draw(CombatClock *c){
    /* Independent per-hunt stream. Never advance the game's RNG. */
    unsigned x=c->seed?c->seed:1;
    x^=x<<13;x^=x>>17;x^=x<<5;c->seed=x;
    return x;
}
static int brutal_roll(CombatClock *c){
    return (next_draw(c)&3)==0;
}
