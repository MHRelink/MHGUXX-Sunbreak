#pragma once
/* Keep the GU hunter visible in the space between the two equipment panes. */
static void equipment_list(const Brush *b,const Preview *v,float x,int focus){
    const BoxMenu *m=v->m;
    const Outfit *o=&v->proposed.db.outfit;
    window_frame(b,x,148,451,783,focus);
    plaque(b,x+68,130,314,TR("装备一览","Equipment"));
    for(unsigned j=0;j<PARTS;j++){
        float y=204+j*101;
        int hot=focus&&v->part==j;
        row(b,x+18,y,415,90,hot);
        tile(b,x+37,y+12,65,65,hot);
        symbol(b,j,x+69,y+45,52,part_color(m,o,j));
        word(b,x+118,y+25,288,25,CREAM,0,piece_name(m,o,j));
        word(b,x+118,y+63,104,22,GOLD,0,name(m,kinds[j]));
        if(!j)socket_icon(b,x+245,y+65,m->gear.piece[0].special,o->rampage,1);
        sockets(b,m,x+293,y+65,o,j);
    }
}
static void differences(const Brush *b,const Preview *v,float x,float y,float w){
    const Stats *a=&v->before,*z=&v->stats;
    divider(b,x,y,w,TR("技能变化","Skill Changes"),GOLD);
    unsigned n=0;
    for(unsigned k=1;k<SKILLS&&n<6;k++){
        if(a->total[k]==z->total[k])continue;
        float h=y+56+46*n++;
        gem_mark(b,x+18,h,k);
        if(z->total[k]>skills[k].cap)
            number(b,x+46,h,w-215,23,GOLD,0,"%s  (+%u)",name(v->m,skills[k].name),z->total[k]-skills[k].cap);
        else word(b,x+46,h,w-215,23,CREAM,0,name(v->m,skills[k].name));
        number(b,x+w-112,h,68,24,DIM,2,"Lv %u",a->level[k]);
        tri(b,x+w-92,h-7,x+w-80,h,x+w-92,h+7,BRASS);
        number(b,x+w-5,h,65,24,delta(a->level[k],z->level[k]),2,"Lv %u",z->level[k]);
        line_rule(b,x,h+21,w);
    }
    if(!n)word(b,x+w/2,y+65,w-14,23,DIM,1,TR("没有变化","No change"));
}
static void jewel_label(const Brush *b,const BoxMenu *m,const Outfit *o,unsigned j,unsigned key,
                        float x,float y,float w,int candidate){
    const NativeGem *d=original(m,o,m->part,j);
    if(known(key)){
        const Item *g=catalog+key;
        number(b,x,y,w,23,CREAM,0,"%s  【%u】",m->as_skill?name(m,skills[g->skill.id].name):item_name(m,key),g->special);
    }else if(!key&&d){
        unsigned id=d->skill[0].id?d->skill[0].id:d->skill[1].id;
        if(id)number(b,x,y,w,23,BLUE,0,"GU   %s",name(m,skills[id].name));
        else number(b,x,y,w,23,BLUE,0,"GU   #%u",d->id);
    }else word(b,x,y,w,24,DIM,0,candidate?TR("卸下","Remove"):TR("空","Empty"));
}
static void slots_panel(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Outfit *o=&v->state->profile.db.outfit;
    int pick=view(m)==PICK_GEM;
    unsigned slot=pick?m->hole:active(m);
    window_frame(b,475,148,484,402,!pick);
    plaque(b,560,130,314,TR("装卸装饰品","Set Decorations"));
    divider(b,506,205,421,piece_name(m,o,m->part),GOLD);
    unsigned n=0;
    for(unsigned j=0;j<=SOCKETS;j++){
        unsigned size=socket_size(o,&m->gear,m->part,j);
        if(!size)continue;
        float y=256+67*n++;
        unsigned key=jewel_at(o,m->part,j);
        row(b,498,y,438,57,slot==j);
        socket_icon(b,537,y+28,size,known(key)?key:!key&&original(m,o,m->part,j)?NO_GEM:0,j==SOCKETS);
        jewel_label(b,m,o,j,key,575,y+28,286,0);
        number(b,911,y+28,70,21,j==SOCKETS?CORAL:GOLD,2,"Lv %u",size);
    }
}
static void picker(const Brush *b,const Preview *v,int craft){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    const Outfit *o=&p->db.outfit;
    unsigned start=index_of(m)/8*8;
    int charm=view(m)==PICK_CHARM||(craft&&m->category==0);
    float x=craft?24:charm?476:958,w=craft?575:charm?542:552;
    const char *title=craft?name(m,crafts[m->category]):charm?TR("更换护石","Change Talisman"):
        m->hole==SOCKETS?TR("百龙装饰品","Rampage Decorations"):TR("装饰品一览","Decorations");
    window_frame(b,x,148,w,783,1);
    plaque(b,x+(w-314)/2,130,314,title);
    word(b,x+51,213,w-219,24,GOLD,0,m->as_skill?TR("技能名","Skill"):TR("名称","Name"));
    word(b,x+w-49,213,152,23,GOLD,2,craft?TR("持有数","Owned"):TR("装备中","Equipped"));
    for(unsigned r=0;r<8&&start+r<m->count;r++){
        unsigned i=start+r,k=m->choice[i];
        const Item *g=known(k)?catalog+k:NULL;
        float y=245+r*76;
        row(b,x+24,y,w-48,66,index_of(m)==i);
        if(g)icon(b,x+60,y+33,42,k);
        else symbol(b,charm?CHARM:JEWEL,x+60,y+33,42,DIM);
        if(charm){
            if(!k)number(b,x+99,y+33,w-207,24,BLUE,0,"GU   %s",piece_name(m,&(Outfit){0},CHARM));
            else{
                word(b,x+99,y+33,w-325,24,CREAM,0,m->as_skill?name(m,skills[g->skill.id].name):item_name(m,k));
                for(unsigned j=0;j<3;j++)socket_icon(b,x+w-224+41*j,y+32,g->hole[j],0,0);
            }
        }else if(craft){
            number(b,x+99,y+33,w-201,24,CREAM,0,"%s  【%u】",m->as_skill?name(m,skills[g->skill.id].name):item_name(m,k),g->special);
        }else jewel_label(b,m,o,m->hole,k,x+99,y+33,w-234,1);
        if(craft)number(b,x+w-48,y+33,75,24,CREAM,2,"%u / %u",p->stock[k],g->limit);
        else if(k==(charm?o->charm:jewel_at(o,m->part,m->hole)))
            word(b,x+w-48,y+33,45,26,JADE,2,"E");
        else if(!charm&&g)number(b,x+w-48,y+33,73,24,CREAM,2,"%u",p->stock[k]-in_use(o,k));
    }
    number(b,x+w/2,888,176,24,CREAM,1,"%u   /   %u",start/8+1,(m->count+7)/8);
}
static void decorations(const Brush *b,const Preview *v){
    enum View page=view(v->m);
    equipment_list(b,v,24,page==SLOT_PARTS);
    if(page==SLOTS||page==PICK_GEM)slots_panel(b,v);
    if(page==PICK_GEM||page==PICK_CHARM){
        picker(b,v,0);
        float x=page==PICK_CHARM?1018:475;
        window_frame(b,x,551,484,380,0);
        differences(b,v,x+28,594,428);
    }
    detail(b,v);
}
static void inventory(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Vault *vault=&m->vault;
    window_frame(b,24,148,553,783,1);
    plaque(b,143,130,314,TR("更换装备","Change Equipment"));
    badge(b,72,209,"L");badge(b,528,209,"R");
    for(unsigned j=0;j<PARTS;j++){
        float x=129+j*57;
        int hot=m->part==j;
        tile(b,x-26,183,52,52,hot);
        symbol(b,j,x,209,37,hot?GOLD:CREAM);
    }
    for(unsigned j=0;j<ROWS&&vault->first+j<vault->total;j++){
        const Candidate *c=vault->page+j;
        int hot=index_of(m)==j+vault->first;
        float y=257+j*75;
        row(b,48,y,504,64,hot);
        symbol(b,m->part,87,y+32,44,c->worn?JADE:c->valid?CREAM:RULE);
        word(b,126,y+32,260,24,CREAM,0,c->valid?c->item.label:TR("无法预览","Unavailable"));
        for(unsigned i=0;i<3;i++)socket_icon(b,399+i*38,y+32,c->item.holes[i],0,0);
        if(c->worn)word(b,513,y+32,30,25,JADE,1,"E");
    }
    number(b,300,890,250,25,CREAM,1,"%u   /   %u",vault->first/ROWS+1,(vault->total+ROWS-1)/ROWS);
    if(v->previewing){
        window_frame(b,576,148,499,783,0);
        plaque(b,670,130,314,TR("装备比较","Compare Equipment"));
        const Stats *s=&v->stats,*old=&v->before;
        heading(b,627,204,394,TR("装备后的能力值","Stats after equipping"));
        value(b,626,276,398,TR("攻击力","Attack"),old->attack,s->attack,"%d");
        value(b,626,321,398,TR("会心率","Affinity"),old->affinity,s->affinity,"%d%%");
        value(b,626,366,398,TR("防御力","Defense"),old->defense,s->defense,"%d");
        differences(b,v,607,447,435);
        unsigned k=vault->slot[index_of(m)];
        number(b,825,843,393,23,GOLD,1,TR("装备箱  第 %u 页  第 %u 格","Equipment Box   Page %u   Slot %u"),k/100+1,k%100+1);
        detail(b,v);
    }
}
