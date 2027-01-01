/* MHGU 1.4.0. Read the live local equipment view through RM. Every object
 * pointer and virtual function is freshly bound for this synchronous call.
 * Never transport pointers to HUD, profiles or other modules. */
#pragma once
#include "gu_memory.h"
enum { ITEM_BOX=0x1858438, EQUIPMENT_TABLE=0x1856b18, DECO_TABLE=0x18583a8,
       NATIVE_INFO=0x1747bb4, NATIVE_HUNTER=0x174f2b4 };
static unsigned half(Addr addr){
    uint16_t n=0;
    if(addr)host->guest_read_bytes(host,addr,&n,sizeof n);
    return n;
}
static int signed_half(Addr addr){return (int16_t)half(addr);}
static unsigned method(Addr object,unsigned index,unsigned arg){
    Addr table=read_word(object),fn=table?read_word(table+index):0;
    if(fn<=base||fn-base>=0x13f2000||(fn&3))return 0;
    return gu(fn-base,object,arg,0,0);
}
static Addr equipped_info(void){
    Addr m=read_word(base+PLAYER_MANAGER);
    if(!m)return 0;
    Addr info=gu(0x275a30,m,0,0,0);
    if(!info||read_word(info)!=base+NATIVE_INFO||read_byte(info+1236)!=SB_DB||
       read_byte(info+1241)!=0||(half(info+0x1c)&31)!=SB_DB+7)return 0;
    return info;
}
static Addr local_actor(Addr info){
    Addr game=read_word(base+GAME_CONTROL),pm=read_word(base+PLAYER_MANAGER);
    unsigned i=game?read_word(game+0x30):4;
    if(!pm||i>=4||!info)return 0;
    Addr a=read_word(pm+0x1c+4*i);
    return a&&read_word(a)==base+NATIVE_HUNTER&&read_word(a+0x13c4)==info&&
           !read_word(a+0x13c8)?a:0;
}
static int correct_slot(unsigned slot){
    Addr m=read_word(base+SLOT_MANAGER);
    return m&&slot<3&&read_word(m+64)==slot;
}
static int read_piece(Piece *p,unsigned part,Addr row,Addr tables){
    unsigned flags=half(row+4),kind=flags&31,lv=flags>>5&31;
    p->series=(uint16_t)half(row+6);
    if(!kind&&!p->series)return part!=WEAPON;
    if(!p->series||kind!=(part==WEAPON?SB_DB+7:part))return 0;
    p->kind=(uint8_t)kind;p->rank=(uint8_t)(lv+1);
    p->appearance=(uint16_t)half(row+8);
    Addr obj=gu(0x13f03c,tables,row,0,0);
    if(!obj||!read_word(obj))return 0;
    /* The stock equipment name helper uses the upgrade-specific accessor. */
    Addr label=method(obj,188,lv);
    char text[sizeof p->label]={0};
    if(label&&!host->guest_read_bytes(host,label,text,sizeof text)&&memchr(text,0,sizeof text))
        label_copy(p->label,sizeof p->label,text);
    if(!p->label[0])snprintf(p->label,sizeof p->label,"GU #%u",p->series);
    unsigned sockets=gu(0xdb5c4,row,0,0,0);
    if(sockets>SOCKETS)return 0;
    int def=(int16_t)gu(0xdbe74,row,0,0,0);
    if(part==WEAPON){
        p->bonus=def;
        p->power=(int16_t)gu(0xdb7e0,row,0,0,0);
        p->affinity=(int16_t)gu(0xdb88c,row,0,0,0);
        if(p->power<1||p->power>1600||p->affinity< -100||p->affinity>100)return 0;
        p->edge=gu(0xdb900,row,0,0,0);
        Addr level=method(obj,216,lv);
        if(level&&read_word(tables+252)){
            unsigned curve=method(level,32,0);
            Addr data=gu(0x13f290,tables,curve,0,0);
            if(data)for(unsigned i=0;i<7;i++)p->sharp[i]=half(data+4+2*i);
        }
        for(unsigned j=0;j<2;j++){
            p->element[j]=(int)gu(0xdb984,row,j,0,0);
            p->amount[j]=(int16_t)gu(0xdba5c,row,j,0,0);
            if(p->element[j]<0||p->element[j]>9||p->amount[j]<0)p->element[j]=p->amount[j]=0;
        }
    }else if(part==CHARM){
        /* GU stores many different talismans under the same rarity ID. */
        p->charm_traits=read_word(row+16);
        for(unsigned i=0;i<2;i++)
            p->skill[i]=convert_tree(read_byte(row+16+i),(int8_t)read_byte(row+18+i),1);
    }else{
        p->power=def;
        for(unsigned i=0;i<5;i++){
            p->resist[i]=(int16_t)gu(0xdbf78,row,i,0,0);
            unsigned tree=method(obj,328,i);
            int points=(int8_t)method(obj,332,i);
            /* GU gates special series effects by the actual upgrade level. */
            Addr skills_manager=read_word(base+0x1896c20);
            if(tree&&tree<206&&skills_manager){
                unsigned long_path=method(obj,148,0)>10;
                if(gu(0x4d2fa0,skills_manager,tree,0,0)==1){
                    if(long_path&&lv<5)points=0;
                }else if(gu(0x4d2fdc,skills_manager,tree,0,0)&&lv<(long_path?13u:3u))points=0;
            }
            p->skill[i]=convert_tree(tree,points,0);
        }
    }
    project(p,part,sockets);
    Addr decos=read_word(base+DECO_TABLE);
    for(unsigned j=0;j<SOCKETS;j++){
        unsigned id=half(row+10+2*j);
        if(!id)continue;
        NativeGem *d=p->original+j;
        d->id=(uint16_t)id;
        if(!p->holes[j])p->holes[j]=1;
        /* A mod-added jewel may be outside GU's table. Preserve its ID and
         * never index past the vanilla table on behalf of another module. */
        if(!decos||id<0xa4e||id>=0xa4e + 251)continue;
        Addr data=gu(0x194230,decos,id,0,0);
        if(!data)continue;
        for(unsigned n=0;n<2;n++)
            d->skill[n]=convert_gem(read_byte(data+5+n),(int8_t)read_byte(data+7+n),read_byte(data+4));
    }
    return 1;
}
static void read_materials(Gear *g){
    Addr box=read_word(base+ITEM_BOX);
    for(unsigned i=0;i<MATERIALS;i++)
        g->material[i]=box?gu(0x199048,box,339+i,0,0):0;
}
static int gu_active(Addr info,unsigned id){
    Addr p=read_word(info+0x18c);
    return p&&id<328&&((read_word(p+0x3dc+4*(id/32))>>(id%32))&1u);
}
static int native_attack(Addr info){
    if(gu_active(info,29)||gu_active(info,274)||gu_active(info,292)||gu_active(info,283)||
       gu_active(info,301)||gu_active(info,309))return 20;
    if(gu_active(info,30)||gu_active(info,300))return 15;
    if(gu_active(info,31))return 10;
    if(gu_active(info,32))return -5;
    if(gu_active(info,33))return -10;
    return gu_active(info,34)?-15:0;
}
static int capture(Hunter *h,int smith){
    if(!h||h->in_quest||!correct_slot(h->profile.slot))return 0;
    Addr info=equipped_info(),tables=read_word(base+EQUIPMENT_TABLE);
    Gear g={0};
    if(!info||!tables)return 0;
    for(unsigned i=0;i<PARTS;i++)
        if(!read_piece(g.piece+i,i,info+0x18+44*i,tables))return 0;
    if(info!=equipped_info())return 0;
    /* Show item bonuses only when they can be distinguished on the GU
     * sheet. These display deltas are never sent back into combat. */
    int d=g.piece[0].bonus;
    for(unsigned i=HEAD;i<=LEGS;i++)d+=g.piece[i].power;
    int da=signed_half(info+0x320)-g.piece[0].power-native_attack(info);
    int dd=signed_half(info+0x34a)-d;
    if(da==6||da==9||da==15)g.extra_raw=da;
    if(dd==1||dd==13||dd==19||dd==31)g.extra_def=dd;
    g.hr=half(info+0x554);
    if(smith)read_materials(&g);
    h->gear=g;
    reconcile(&h->profile.db.outfit,&g);
    h->subject=info;
    return 1;
}
