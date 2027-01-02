/* A proof-of-ownership recipe uses a GU original jewel as a reusable
 * prerequisite. Only the independent accessory count can be changed. */
#pragma once
enum Receipt { CRAFT_OK, LOCKED, FULL, MISSING, UNSAVED };
static enum Receipt craft(Hunter *h,unsigned key){
    if(!editable(h)||!known(key))return LOCKED;
    const Item *item=catalog+key;
    Profile next=h->profile;
    if(next.stock[key]>=item->limit)return FULL;
    if(!h->gear.material[item->material]&&!h->sandbox)return MISSING;
    next.stock[key]++;
    if(!apply(h,next))return UNSAVED;
    log_line("crafted key=%u quantity=%u",key,next.stock[key]);
    return CRAFT_OK;
}
static void release_hunt(Hunter *h){
#ifdef SB_PLANNER
    publish_owner(0);
    unbind_gauge(h);
#endif
    h->in_quest=h->custom=h->active=h->connected=0;
    h->actor=h->subject=h->flags=0;
    h->frozen=(SbSnapshot){0};
#ifdef SB_PLANNER
    h->gauge=(BladeGauge){0};
    h->hunt_plan=(Plan){0};
    h->clock=(CombatClock){0};h->ramp=0;h->berserk_pool=0;
#endif
    memset(&h->stats,0,sizeof h->stats);
    log_line("quest released");
}
