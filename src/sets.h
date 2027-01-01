#pragma once
static void sets_window(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    const Loadouts *db=&v->state->profile.db;
    unsigned n=active(m);
    equipment_list(b,v,24,0);
    window_frame(b,475,148,1038,783,1);
    plaque(b,837,130,314,TR("个人组合一览","Loadouts"));
    divider(b,506,205,391,TR("装备个人组合","Equipment Loadouts"),GOLD);
    fill(b,921,201,4,705,0x737273aau);
    for(unsigned i=0;i<SETS;i++){
        float y=259+i*78;
        const Outfit *o=db->saved+i;
        int saved=!!(db->sets>>i&1);
        row(b,503,y,395,64,i==n);
        number(b,542,y+32,43,25,GOLD,1,"%02u",i+1);
        if(saved){
            int ok=compatible(o,&m->gear);
            word(b,582,y+32,280,23,ok?CREAM:CORAL,0,ok?piece_name(m,o,CHARM):TR("装备不符","Gear mismatch"));
        }else word(b,582,y+32,279,24,DIM,0,"— — — — — —");
    }
    if(db->sets>>n&1){
        const Outfit *o=db->saved+n;
        for(unsigned j=0;j<PARTS;j++){
            float y=226+j*96;
            int match=o->series[j]==m->gear.piece[j].series||(j==CHARM&&o->charm);
            symbol(b,j,980,y,46,match?CREAM:CORAL);
            if(match)word(b,1025,y,274,24,CREAM,0,piece_name(m,o,j));
            else number(b,1025,y,284,24,CORAL,0,"%s    GU #%u",name(m,kinds[j]),o->series[j]);
            if(match)sockets(b,m,1344,y,o,j);
            line_rule(b,954,y+48,522);
        }
    }else {
        badge(b,1093,528,"Y");
        word(b,1130,528,323,25,CREAM,0,TR("登记当前配装","Register current loadout"));
    }
    detail(b,v);
}
