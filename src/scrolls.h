#pragma once
/* The weapon supplies both language versions, row counts and local defaults.
 * Overrides apply at departure and never edit the weapon's private settings. */
static void move_line(const Brush *b,float y,const char *label,unsigned row_id,int hot,int equipped){
    row(b,536,y,375,60,hot);
    lozenge(b,560,y+30,38,38,0x010101ffu);
    lozenge(b,560,y+30,35,35,hot?GOLD:0x414141ffu);
    lozenge(b,560,y+30,32,32,hot?0x63201bffu:0x242426ffu);
    symbol(b,WEAPON,554,y+28,32,CREAM);
    if(equipped)word(b,579,y+46,23,24,JADE,1,"E");
    else number(b,579,y+46,23,22,CREAM,1,"%u",row_id+1);
    word(b,605,y+30,287,25,CREAM,0,label);
}
static void scroll_window(const Brush *b,const Preview *v){
    static const Name controls[]={
        {"鬼人化或鬼人强化中按 A","Press A in Demon or Archdemon Mode."},
        {"拔刀时按武器键（R 或 ZR）","With weapon drawn, press the weapon button (R or ZR)."},
        {"连段中输入方向与攻击","Steer during a combo and continue attacking."},
        {"拔刀时按 ZL + X","With weapon drawn, press ZL + X."},
        {"拔刀时按 ZL + A","With weapon drawn, press ZL + A."}
    };
    const BoxMenu *m=v->m;
    const Profile *p=&v->state->profile;
    const Scrolls *s=&v->state->scrolls;
    if(!s->present)return;
    int first=view(m)==BOOKS,options=view(m)==MOVE_OPTIONS;
    unsigned book=first?active(m):m->book;
    unsigned idx=options?m->move:active(m);
    window_frame(b,24,148,450,242,first);
    plaque(b,92,130,314,TR("迅速切换之书","Swap Scrolls"));
    for(unsigned i=0;i<2;i++){
        float y=205+i*89;
        int hot=i==book;
        bevel(b,64,y-2,368,55,27,hot?BRASS:0x454547ffu);
        bevel(b,68,y+1,360,49,24,hot?0x765634ffu:0x1f1e1effu);
        lozenge(b,113,y+25,38,36,0x040404ffu);
        lozenge(b,113,y+25,34,32,hot?GOLD:0x454547ffu);
        lozenge(b,113,y+25,31,29,DARK);
        Ink tone=i?0x477da9ffu:0xe37e31ffu;
        tri(b,92,y+35,102,y+5,140,y+16,tone);
        tri(b,92,y+35,140,y+16,128,y+47,tone);
        lozenge(b,116,y+25,7,11,0x333135ffu);
        word(b,164,y+25,246,24,CREAM,0,i?TR("迅速切换之书【苍】","Blue Swap Scroll"):
                                                      TR("迅速切换之书【朱】","Red Swap Scroll"));
    }
    window_frame(b,476,148,450,508,!first);
    plaque(b,544,130,314,TR("变更替换技","Change Switch Skills"));
    for(unsigned i=0;i<SB_ACTIONS;i++){
        unsigned pick=action_index(p,s,book,i);
        move_line(b,200+i*90,s->catalog[i][pick].name[!b->zh],i,!first&&idx==i,0);
    }
    if(first)return;
    unsigned stored=action_index(p,s,book,idx),pick=options?active(m):stored;
    if(options){
        fill(b,487,178,426,463,0x03030388u);
        float top=idx>2?236:311;
        window_frame(b,476,top,450,67+90*m->count,1);
        plaque(b,544,top-18,314,TR("选择替换技","Select Switch Skill"));
        for(unsigned i=0;i<m->count;i++){
            move_line(b,top+48+i*90,s->catalog[idx][i].name[!b->zh],idx,i==pick,i==stored);
        }
    }
    const Action *move=&s->catalog[idx][pick];
    window_frame(b,929,148,583,783,0);
    divider(b,970,190,500,move->name[!b->zh],GOLD);
    for(int j=0;j<18;j++)line_rule(b,968,252+j*35,506);
    lines(b,975,236,482,25,35,CREAM,7,move->help[!b->zh]);
    divider(b,970,563,500,TR("操作说明","Controls"),GOLD);
    lines(b,975,619,484,25,35,ACTIVE,3,name(m,controls[idx]));
    word(b,978,761,480,23,DIM,0,selection(p,book,idx)?
        TR("已登记替换技","Custom switch skill"):TR("跟随双刀 MOD 的个人设置","Using standalone settings"));
    lines(b,976,828,481,24,34,GOLD,2,p->style!=SUNBREAK?
        TR("选择曙光战斗风格后生效。","Select Sunbreak combat style to apply these settings."):
        TR("出发时锁定两本书，任务中可用疾替换书。","Both scrolls lock on departure. Swap between them during a quest."));
    detail(b,v);
}
