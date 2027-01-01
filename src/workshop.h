/* The pilot consumes its own workshop tickets. A recipe and the ticket debit
 * are one SB02 commit. GU's money, materials and item table are not writable
 * from this code. No reward for loading, abandoning or failing a quest. */
#pragma once

static unsigned price(unsigned key){
    if(!known(key))return 0;
    const Item *g=&catalog[key];
    if(g->kind==WEAPON)return 3;
    if(g->kind==CHARM||g->special>=3)return 2;
    return 1;
}
enum Receipt { CRAFT_OK, NO_KIT, FULL, LOW_FUNDS, UNSAVED };
static enum Receipt craft(Hunter *h,unsigned key){
    if(!editable(h)||!h->profile.granted||!known(key))return NO_KIT;
    Profile next=h->profile;
    if(next.stock[key]>=limit(key))return FULL;
    unsigned cost=price(key);
    if(!cost||next.tickets<cost)return LOW_FUNDS;
    next.tickets-=cost;
    next.stock[key]++;
    if(!apply(h,next))return UNSAVED;
    log_line("crafted key=%u quantity=%u tickets=%u",key,next.stock[key],next.tickets);
    return CRAFT_OK;
}
static void observe_result(Hunter *h,unsigned quest,unsigned phase,unsigned result,unsigned subphase){
    if(!h||!h->in_quest||!h->profile.gear||!quest)return;
    if(phase==2&&(h->flags&SB_EQUIPPED)&&!h->started){
        h->started=quest;
        log_line("W11 hunt in progress departure=%u",h->frozen.departure);
    }
    if(h->started==quest&&phase==3&&subphase<8&&!h->finished){
        h->finished=1;
        h->reward=result==0||result==3;
        log_line("quest result=%u reward=%u",result,h->reward);
    }
}
static void release_hunt(Hunter *h){
    h->in_quest=0;
    memset(&h->equipment,0,sizeof h->equipment);
    if(h->reward&&h->profile.tickets<9999){
        Profile p=h->profile;
        p.tickets=p.tickets>9996?9999:p.tickets+3;
        if(!apply(h,p))log_line("ticket save failed, inventory unchanged");
    }
    h->reward=h->started=h->finished=0;
    log_line("quest released");
}
