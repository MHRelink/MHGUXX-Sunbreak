#pragma once
static void sets_window(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    unsigned n=view(m)==COMBINATIONS?active(m):m->kit;
    equipment_list(b,v,24,0);
    window_frame(b,475,148,1038,783,1);
    plaque(b,837,130,314,TR("个人组合一览","Loadouts"));
    divider(b,506,196,391,TR("装备个人组合","Equipment Loadouts"),GOLD);
    fill(b,921,201,4,705,0x737273aau);
    word(b,550,256,336,23,GOLD,0,TR("装备与装饰品","Equipment and Jewels"));
    for(unsigned i=0;i<SETS;i++){
        float y=298+i*72;
        int hot=i==n;
        bevel(b,553,y,337,63,8,0x000000ffu);
        bevel(b,556,y+3,331,57,7,hot?0xc39c56ffu:0x454546ffu);
        bevel(b,559,y+6,325,51,6,hot?0x725936ffu:0x202023ffu);
        number(b,526,y+32,34,26,CREAM,1,"%u",i+1);
        word(b,574,y+32,294,24,CREAM,0,(p->sets>>i)&1?item_name(m,p->saved[i].part[0]):"————————");
    }
    word(b,695,893,186,24,CREAM,1,"1 / 1");
    if((p->sets>>n)&1){
        const Outfit *o=p->saved+n;
        for(unsigned j=0;j<PARTS;j++){
            float y=238+j*91;
            icon(b,979,y,45,o->part[j]);
            word(b,1013,y,242,25,CREAM,0,item_name(m,o->part[j]));
            sockets(b,1304,y,o,j);
            line_rule(b,953,y+40,522);
        }
        detail(b,v);
    }else{
        badge(b,1140,528,"A");
        word(b,1170,528,296,25,CREAM,0,TR("登记个人组合","Register Loadout"));
        window_frame(b,1510,148,378,783,0);
        plaque(b,1542,130,314,TR("状态","Status"));
        lozenge(b,1699,531,84,84,0x292929ffu);
        lozenge(b,1699,531,66,66,0x030303ffu);
        word(b,1699,531,118,24,DIM,1,TR("无信息","No info"));
    }
    if(view(m)==KIT){
        window_frame(b,560,451,420,202,1);
        ribbon(b,582,491,366,TR("登记当前装备","Register Set"),!active(m));
        ribbon(b,582,556,366,TR("使用此组合","Use Set"),active(m));
    }
}
