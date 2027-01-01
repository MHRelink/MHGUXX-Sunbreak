#pragma once
/* The smith's list, preview and materials panels share the same recipe
 * key. Spending is confined to the hunter's separate ticket ledger. */
static void choose_dialog(const Brush *b,const BoxMenu *m,const char *question,const char *yes){
    fill(b,0,0,1920,1080,0x00000084u);
    window_frame(b,609,374,702,332,1);
    word(b,960,459,614,28,CREAM,1,question);
    ribbon(b,763,518,394,TR("取消","Cancel"),!active(m));
    ribbon(b,763,584,394,yes,active(m));
}
static void material(const Brush *b,const Preview *v,float x,float width){
    unsigned k=v->item,owned=v->state->profile.stock[k],wallet=v->state->profile.tickets;
    unsigned need=price(k);
    divider(b,x,535,width,TR("生产素材","Required Materials"),GOLD);
    for(int i=0;i<3;i++)line_rule(b,x,611+44*i,width);
    lozenge(b,x+25,587,15,14,0xd7a139ffu);
    lozenge(b,x+25,587,9,8,0x825624ffu);
    word(b,x+54,586,width-243,25,CREAM,0,TR("曙光工票","SB Ticket"));
    number(b,x+width-141,586,91,25,CREAM,2,"×    %u",need);
    number(b,x+width-12,586,95,25,wallet<need?CORAL:CREAM,2,"%u",wallet);
    number(b,x+21,638,width-42,24,owned==limit(k)?JADE:DIM,0,
           TR("持有数     %u / %u","Owned     %u / %u"),owned,limit(k));
    lines(b,x+21,741,width-42,23,33,DIM,3,
        TR("使用曙光装备，以双刀完成任务可获得 3 张工票。","Clear a quest with Sunbreak gear and Dual Blades to earn 3 tickets."));
    heading(b,x,855,width,"");
    word(b,x+25,870,177,24,GOLD,0,TR("所需工票","Ticket Cost"));
    number(b,x+width-38,870,132,26,wallet>=need?ACTIVE:CORAL,2,"%u",need);
}
static void make_gems(const Brush *b,const Preview *v){
    unsigned k=v->item;
    const BoxMenu *m=v->m;
    const Item *g=&catalog[k];
    unsigned id=g->skill[0].id,n=g->skill[0].level;
    char info[172];
    gem_list(b,v,24,1);
    window_frame(b,915,60,596,455,0);
    window_frame(b,915,520,596,411,0);
    tile(b,960,88,69,69,0);icon(b,994,123,58,k);
    number(b,1041,98,406,26,GOLD,0,TR("%s【%u】","%s [%u]"),item_name(m,k),g->special);
    line_rule(b,1041,121,402);
    word(b,1056,155,385,25,CREAM,0,name(m,kinds[g->kind]));
    line_rule(b,1041,180,402);
    number(b,1455,237,294,25,CREAM,2,TR("持有数     %u","Owned     %u"),v->state->profile.stock[k]);
    fill(b,947,269,524,2,0x77777affu);
    skill_row(b,m,971,289,484,id,n,n);
    lines(b,980,386,473,25,35,CREAM,3,effect_line(b,id,n,info,sizeof info));
    material(b,v,971,487);
    ranks(b,v,id,n);
}
static void catalog_page(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    unsigned at=index_of(m),k=v->item,page=at/7;
    if(m->category==3){make_gems(b,v);return;}
    mannequin(b,v);
    window_frame(b,475,148,1038,783,0);
    badge(b,650,126,"L");
    for(unsigned i=0;i<4;i++){
        float x=687+i*171;
        int hot=i==m->category;
        bevel(b,x,105,171,46,4,0x080708ffu);
        bevel(b,x+2,107,167,42,3,hot?0x725829ffu:0x2a2419ffu);
        if(hot)fill(b,x+4,110,162,2,0xe5c078ffu);
        word(b,x+86,126,151,24,hot?CREAM:DIM,1,name(m,crafts[i]));
    }
    badge(b,1417,126,"R");
    fill(b,989,174,3,737,0x77777affu);
    divider(b,512,186,440,m->category?name(m,crafts[m->category]):TR("生产武器","Forge Weapons"),GOLD);
    if(m->category==1)armor_rows(b,v,512,236,134,1);
    else{
        for(unsigned i=0;i<7&&page*7+i<m->count;i++){
            unsigned j=page*7+i,key=m->choice[j];
            float y=235+i*96;
            row(b,511,y,445,74,j==at);
            tile(b,531,y+11,52,52,0);icon(b,557,y+37,43,key);
            word(b,601,y+37,308,25,CREAM,0,item_name(m,key));
            if(p->stock[key]==limit(key))disc(b,920,y+37,6,JADE);
            else if(p->tickets<price(key))disc(b,920,y+37,6,CORAL);
        }
        if(m->count>7)number(b,747,896,284,24,DIM,1,"%u / %u",page+1,(m->count+6)/7);
    }
    divider(b,1021,186,460,item_name(m,k),CREAM);
    black_frame(b,1024,216,452,294);
    showcase(b,1250,351,.98f,k);
    material(b,v,1026,444);
}
