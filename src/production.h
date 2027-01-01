#pragma once
static void choose_dialog(const Brush *b,const BoxMenu *m,const char *question,const char *yes){
    fill(b,0,0,1920,1080,0x00000084u);
    window_frame(b,609,374,702,332,1);
    word(b,960,459,614,28,CREAM,1,question);
    ribbon(b,763,518,394,yes,!active(m));
    ribbon(b,763,584,394,TR("取消","Cancel"),active(m));
}
static void catalog_page(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    unsigned k=active(m);
    const Item *g=catalog+k;
    unsigned n=m->gear.material[g->material];
    picker(b,v,1);
    window_frame(b,598,148,912,783,0);
    plaque(b,897,130,314,TR("生产装备","Forge Equipment"));
    tile(b,671,235,111,111,0);
    icon(b,726,291,89,k);
    word(b,823,266,526,34,CREAM,0,item_name(m,k));
    word(b,823,320,236,24,GOLD,0,name(m,kinds[g->kind]));
    if(g->kind==CHARM)for(unsigned j=0;j<3;j++)socket_icon(b,1218+47*j,321,g->hole[j],0,0);
    else socket_icon(b,1218,321,g->special,k,g->kind==RAMPAGE);
    divider(b,646,419,813,TR("发动技能","Skills"),GOLD);
    unsigned id=g->skill.id;
    skill_row(b,m,681,467,345,id,g->skill.level,g->skill.level);
    char text[164];
    lines(b,1086,485,335,24,32,CREAM,4,effect_line(b,id,g->skill.level,text,sizeof text));
    divider(b,646,642,813,TR("生产条件","Requirements"),GOLD);
    row(b,671,702,759,58,0);
    symbol(b,JEWEL,719,729,43,n?JADE:DIM);
    word(b,763,732,375,24,CREAM,0,name(m,materials[g->material]));
    number(b,1387,732,180,26,n?CREAM:CORAL,2,"%u    /    1",n);
    lines(b,691,819,704,24,34,DIM,2,TR("道具箱中持有对应原珠即可生产，不消耗素材。",
        "Keep the required jewel in your GU item box. It will not be consumed."));
    detail(b,v);
}
