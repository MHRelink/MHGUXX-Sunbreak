#pragma once
/* The list in the pause menu docks to the right, while the list at a box
 * leaves space on the left for the preview. The item box has no GU index. */
static void loadout_row(const Brush *b,const BoxMenu *m,float x,float y,float w,unsigned item,int hot){
    row(b,x,y,w,67,hot);
    if(item){
        tile(b,x+14,y+10,47,47,0);
        icon(b,x+37,y+33,38,item);
    }else symbol(b,CHARM,x+37,y+33,34,0x66666affu);
    word(b,x+71,y+33,w-89,25,item?CREAM:0x808081ffu,0,
         item?item_name(m,item):TR("花链　无装备","Petalace   None"));
}
static void equipment_list(const Brush *b,const Preview *v,float x,int focus){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    int compact=m->reader||view(m)==COMBINATIONS||view(m)==KIT||view(m)==OVERWRITE;
    window_frame(b,x,148,450,783,focus);
    plaque(b,x+68,130,314,TR("装备一览","Equipment List"));
    float first=compact?235:192,step=compact?84:80;
    if(compact)word(b,x+225,194,387,23,DIM,1,p->gear?TR("曙光装备","Sunbreak Gear"):
         TR("曙光配装预览","Sunbreak Preview"));
    unsigned part=view(m)==ARMORY?active(m):v->part;
    for(unsigned i=0;i<8;i++){
        unsigned j=i==6?PARTS:i==7?CHARM:i;
        int hot=focus&&part==j&&j<PARTS;
        loadout_row(b,m,x+32,first+step*i,386,j<PARTS?p->outfit.part[j]:0,hot);
    }
    if(!compact&&view(m)!=SLOT_PARTS){
        float y=first+8*step;
        row(b,x+32,y,386,67,part==PARTS||view(m)==ALL_ITEMS);
        tile(b,x+46,y+10,47,47,0);
        for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
            fill(b,x+52+i*12,y+18+11*j,10,8,CREAM);
        word(b,x+103,y+33,280,25,CREAM,0,TR("装备箱","Equipment Box"));
    }
    if(!focus&&!compact)fill(b,x+11,181,428,729,0x0000006eu);
}
static void armor_rows(const Brush *b,const Preview *v,float x,float y,float step,int store){
    const BoxMenu *m=v->m;
    unsigned focus=store?v->item:active(m);
    unsigned family_id=catalog[focus].family;
    int all=view(m)==SUIT;
    const Profile *p=&v->state->profile;
    for(unsigned f=1;f<6;f++){
        float sy=y+step*(f-1);
        unsigned first=6+5*(f-1);
        int hot=f==family_id;
        float w=459;
        bevel(b,x-3,sy-3,w+6,119,9,hot?0xbca150ffu:0x020202ffu);
        bevel(b,x,sy,w,113,7,0x292622ffu);
        fill(b,x+4,sy+30,w-8,78,0x161618ffu);
        bevel(b,x+4,sy+3,w-8,35,4,hot?0x886c35ffu:0x111829ffu);
        braid(b,x+9,sy+12,w-18,36,18,hot?0x36240866u:0x8094bb39u);
        word(b,x+12,sy+19,362,24,CREAM,0,name(m,family[f].name));
        if(store){
            tile(b,x+27,sy+48,50,50,0);
            symbol(b,CHEST,x+52,sy+73,40,has_suit(p,first)?JADE:CREAM);
        }
        for(unsigned j=0;j<5;j++){
            float cx=x+(store?142:78)+j*(store?65:75),cy=sy+73;
            unsigned id=first+j;
            int on=all?hot:focus==id;
            tile(b,cx-25,cy-25,50,50,on);
            if(p->stock[id]||store)icon(b,cx,cy,41,id);
            if(id==p->outfit.part[j+HEAD])word(b,cx+19,cy+19,21,18,JADE,1,"E");
            else if(p->stock[id]&&store)disc(b,cx+19,cy+19,5,JADE);
        }
    }
}
static void black_frame(const Brush *b,float x,float y,float w,float h){
    bevel(b,x,y,w,h,10,0x373737ffu);
    bevel(b,x+3,y+3,w-6,h-6,9,0x080808ffu);
    edge(b,x+9,y+9,w-18,h-18,1.5f,0x212121ffu);
}
static void grid(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    divider(b,985,116,457,item_name(m,v->item),GOLD);
    black_frame(b,960,162,520,345);
    showcase(b,1220,325,1.16f,v->item);
    for(unsigned i=0;i<50;i++){
        float cx=978+i%10*53.6f,cy=565+i/10*61.6f;
        tile(b,cx-24,cy-24,48,48,i==index_of(m));
        if(i<m->count){
            unsigned k=m->choice[i];
            icon(b,cx,cy,38,k);
            if(k==v->state->profile.outfit.part[catalog[k].kind])word(b,cx+15,cy+15,20,18,JADE,1,"E");
        }
    }
    number(b,1218,879,248,24,CREAM,1,"%u   /   %u",index_of(m)+1,m->count);
}
static void change_gear(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    enum View page=view(m);
    int all=page==SUIT;
    int picking=page!=ARMORY;
    if(m->reader){equipment_list(b,v,1064,1);return;}
    equipment_list(b,v,473,!picking);
    if(!picking)return;
    window_frame(b,920,49,596,882,1);
    plaque(b,1061,31,314,TR("装备箱","Equipment Box"));
    if(all||in_armor_grid(m)){
        window_frame(b,473,148,450,403,1);
        plaque(b,540,130,314,TR("装备预览","Equipment Preview"));
        divider(b,508,202,384,all?name(m,family[catalog[active(m)].family].name):item_name(m,v->item),CREAM);
        black_frame(b,500,236,396,286);
        showcase(b,696,377,1.2f,v->item);
        band(b,978,90,479,38,0x473820ffu);
        badge(b,971,109,"L");badge(b,1467,109,"R");
        word(b,1218,109,397,25,CREAM,1,all?TR("整套防具","Armor Sets"):TR("大师等级","Master Rank"));
        armor_rows(b,v,984,168,140,0);
    }else grid(b,v);
}
static void jewel_slots(const Brush *b,const Preview *v,int rampage){
    const BoxMenu *m=v->m;
    unsigned part=v->part;
    const Outfit *o=&v->state->profile.outfit;
    const Item *g=catalog+o->part[part];
    unsigned normal=(g->hole[0]>0)+(g->hole[1]>0)+(g->hole[2]>0);
    unsigned n=rampage?(g->special!=0):normal;
    float x=469,y=148;
    if(rampage)y+=98+79*(normal?normal:1);
    window_frame(b,x,y,449,75+79*(n?n:1),0);
    plaque(b,x+73,y-18,303,rampage?TR("百龙装饰品","Rampage Decoration"):TR("插槽","Slots"));
    if(!n)word(b,x+224,y+80,342,26,DIM,1,TR("无","None"));
    for(unsigned j=0;j<n;j++){
        unsigned pos=rampage?SOCKETS:part*4+j;
        float sy=y+43+j*79;
        int hot=view(m)==SLOTS&&pos==active(m);
        unsigned key=jewel_at(o,pos);
        row(b,x+25,sy,399,67,hot);
        socket_icon(b,x+65,sy+33,hole_size(o,pos),key,rampage);
        number(b,x+94,sy+33,68,22,GOLD,0,"Lv %u",hole_size(o,pos));
        word(b,x+170,sy+33,230,24,CREAM,0,key?item_name(m,key):"———");
    }
}
static void gem_list(const Brush *b,const Preview *v,float x,int shop){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    unsigned at=view(m)==ASK?m->trail[m->depth-1].index:index_of(m);
    unsigned page=at/8;
    window_frame(b,x,148,596,783,1);
    plaque(b,x+141,130,314,shop?TR("生产装饰品","Forge Decorations"):TR("装饰品","Decorations"));
    bevel(b,x+44,191,302,30,14,0x29282bffu);
    word(b,x+70,204,247,22,GOLD,0,shop?TR("全部","All"):TR("适用插槽","Compatible Slots"));
    for(unsigned i=0;i<8&&page*8+i<m->count;i++){
        unsigned index=page*8+i,k=m->choice[index];
        float y=241+i*76;
        row(b,x+26,y,543,66,at==index);
        if(!k){word(b,x+93,y+32,403,24,CREAM,0,TR("卸下装饰品","Remove Decoration"));continue;}
        icon(b,x+66,y+32,42,k);
        const Item *it=&catalog[k];
        const char *label=m->as_skill?name(m,skills[it->skill[0].id].name):item_name(m,k);
        number(b,x+101,y+32,322,24,CREAM,0,TR("%s【%u】","%s [%u]"),label,it->special);
        unsigned owned=p->stock[k];
        if(shop)number(b,x+544,y+32,96,24,owned==limit(k)?JADE:CREAM,2,"%u",owned);
        else number(b,x+544,y+32,106,24,CREAM,2,"%u / %u",owned-in_use(&p->outfit,k),owned);
    }
    number(b,x+298,892,267,23,CREAM,1,"<    %u / %u    >",page+1,(m->count+7)/8);
}
static void decorations(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    if(view(m)==SLOT_PARTS){equipment_list(b,v,24,1);return;}
    const Outfit *o=&v->state->profile.outfit;
    window_frame(b,24,148,450,149,0);
    plaque(b,92,130,314,TR("装备","Equipment"));
    loadout_row(b,m,57,194,385,o->part[v->part],0);
    jewel_slots(b,v,0);
    if(v->part==WEAPON)jewel_slots(b,v,1);
    if(view(m)!=PICK_GEM)return;
    gem_list(b,v,920,0);
    unsigned old=jewel_at(o,4*m->part+m->hole);
    unsigned id=catalog[active(m)?active(m):old].skill[0].id;
    ranks(b,v,id,v->stats.level[id]);
    if(id){
        window_frame(b,478,683,429,242,0);
        plaque(b,541,667,304,TR("技能变化","Skill Changes"));
        skill_row(b,m,513,743,356,id,v->stats.level[id],v->before.level[id]);
        number(b,692,860,355,25,CREAM,1,"Lv %u   >   Lv %u",v->before.level[id],v->stats.level[id]);
    }
}
