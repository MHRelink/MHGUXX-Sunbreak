/* Phase-one sample. Keys below are local to the core. Never allocate them in
 * GU. Old keys stay reserved when a catalog entry is removed or reordered. */
#pragma once

enum { WEAPON, HEAD, CHEST, ARMS, WAIST, LEGS, CHARM, JEWEL, RAMPAGE, KIND_COUNT };
enum { PARTS=7, SOCKETS=3, CAPACITY=64, SKILLS=149, SETS=8, HELLION=148 };
typedef struct {const char *zh,*en;} Name;
typedef struct {Name name; uint8_t cap;} Skill;
typedef struct { uint8_t id, level; } Grant;
typedef struct {
    Name name;
    uint8_t kind, family, hole[3], special;
    int16_t power; /* raw on weapons, defense on armor */
    int8_t affinity;
    Grant skill[4];
} Item;

static const uint8_t blade_skill[SB_LEVELS]={HELLION,31,131,120,128,138,137,145,104,122};
static const Skill skills[SKILLS]={
    [1]={{"攻击","Attack Boost"},7}, [4]={{"怨恨","Resentment"},5},
    [5]={{"死里逃生","Resuscitate"},3}, [6]={{"看破","Critical Eye"},7},
    [7]={{"超会心","Critical Boost"},3}, [22]={{"匠","Handicraft"},5},
    [23]={{"利刃","Razor Sharp"},3}, [24]={{"弹丸节约","Spare Shot"},3},
    [31]={{"强化持续","Power Prolonger"},3}, [40]={{"纳刀术","Quick Sheathe"},3},
    [43]={{"滑走强化","Affinity Slide"},1}, [51]={{"装填扩充","Ammo Up"},3},
    [57]={{"精灵加护","Divine Blessing"},3}, [58]={{"体力回复量提升","Recovery Up"},3},
    [76]={{"昏厥耐性","Stun Resist"},3}, [88]={{"道具使用强化","Item Prolonger"},3},
    [91]={{"火场怪力","Heroics"},5}, [101]={{"钢壳的恩惠","Kushala Blessing"},4},
    [104]={{"翔虫使","Wirebug Whisperer"},3}, [105]={{"墙面移动","Wall Runner"},3},
    [106]={{"逆袭","Counterstrike"},3}, [108]={{"鬼火缠","Hellfire Cloak"},4},
    [115]={{"业铠【修罗】","Mail of Hellfire"},3}, [116]={{"因祸得福","Coalescence"},3},
    [117]={{"狂龙症【蚀】","Bloodlust"},3}, [120]={{"巧击","Adrenaline Rush"},3},
    [122]={{"合气","Redirection"},2}, [128]={{"刃鳞打磨","Bladescale Hone"},3},
    [130]={{"弱点特效【属性】","Element Exploit"},3}, [131]={{"连击","Burst"},3},
    [137]={{"狂化","Berserk"},2}, [138]={{"风绕","Wind Mantle"},3},
    [145]={{"奋斗","Strife"},3}, [HELLION]={{"鬼人激化","Hellion"},1},
};

typedef struct { Name name; int8_t resist[5]; } Family;
static const Family family[]={
    {{"",""},{0}},
    {{"炎火装束・继","Kamura Legacy"},{2,0,0,0,0}},
    {{"猎人X","Hunter X"},{0,0,0,0,0}},
    {{"祸铠・怨","Sinister Grudge"},{3,-3,-2,1,1}},
    {{"脉动钢龙","Risen Kushala"},{-1,2,-2,3,-3}},
    {{"混茫","Chaotic"},{-4,3,-2,2,-4}}
};

/* Socket digits are ordered largest first. Special means rampage slot size
 * on a weapon, the required size on a jewel. Five talismans are fixed rolls. */
#define HOLES(n) {(n)/100,((n)/10)%10,(n)%10}
#define BLADE(z,e,r,c,h,u) {{z,e},WEAPON,0,HOLES(h),u,r,c,{{0,0}}}
#define ARMOR(f,k,p,h,...) {{NULL,NULL},k,f,HOLES(h),0,p,0,{__VA_ARGS__}}
#define STONE(z,e,h,...) {{z,e},CHARM,0,HOLES(h),0,0,0,{__VA_ARGS__}}
#define GEM(z,e,s,i,v) {{z,e},JEWEL,0,{0},s,0,0,{{i,v}}}
static const Item catalog[CAPACITY]={
    [1]=BLADE("炎火武双剑","Kamura Warrior Blades",240,0,410,2),
    [2]=BLADE("炎火杰双剑","Fine Kamura Blades",320,0,420,2),
    [3]=BLADE("无明连刃【真谛】","Avidya Blades",300,40,200,1),
    [4]=BLADE("巨块双剑阿耳戈斯","Binary Gorgoth",350,0,421,3),
    [5]=BLADE("兄弟剑暴君・改","Diablos Smashers+",360,-15,0,1),
    [6]=ARMOR(1,HEAD,80,200,{57,2},{5,1}),
    [7]=ARMOR(1,CHEST,80,110,{104,2},{105,1},{6,1}),
    [8]=ARMOR(1,ARMS,80,100,{6,2},{91,1},{57,1}),
    [9]=ARMOR(1,WAIST,80,410,{104,1},{6,1}),
    [10]=ARMOR(1,LEGS,80,200,{105,2},{5,1},{43,1}),
    [11]=ARMOR(2,HEAD,82,200,{88,1},{1,2}),
    [12]=ARMOR(2,CHEST,82,100,{1,1},{22,1},{88,1}),
    [13]=ARMOR(2,ARMS,82,200,{40,1},{22,1},{51,1}),
    [14]=ARMOR(2,WAIST,82,110,{76,2},{22,1},{88,1}),
    [15]=ARMOR(2,LEGS,82,200,{76,1},{1,2},{40,1}),
    [16]=ARMOR(3,HEAD,124,300,{108,2},{116,2},{122,1}),
    [17]=ARMOR(3,CHEST,124,410,{115,1},{104,2}),
    [18]=ARMOR(3,ARMS,124,320,{115,1},{106,1},{122,1}),
    [19]=ARMOR(3,WAIST,124,421,{115,1},{116,1}),
    [20]=ARMOR(3,LEGS,124,400,{108,2},{106,2},{104,1}),
    [21]=ARMOR(4,HEAD,124,321,{138,1},{104,3}),
    [22]=ARMOR(4,CHEST,124,321,{101,2},{1,2},{23,2},{24,2}),
    [23]=ARMOR(4,ARMS,124,420,{138,1},{131,2}),
    [24]=ARMOR(4,WAIST,124,310,{101,2},{1,2},{58,3}),
    [25]=ARMOR(4,LEGS,124,440,{138,1},{131,1}),
    [26]=ARMOR(5,HEAD,118,420,{145,1},{6,2},{130,1}),
    [27]=ARMOR(5,CHEST,118,310,{145,1},{6,2},{7,2}),
    [28]=ARMOR(5,ARMS,118,300,{137,1},{117,1},{4,3}),
    [29]=ARMOR(5,WAIST,118,311,{145,1},{6,2},{4,2}),
    [30]=ARMOR(5,LEGS,118,300,{137,1},{117,1},{116,3}),
    [31]=STONE("连击护石","Burst",210,{131,1}),
    [32]=STONE("攻击护石","Attack",310,{1,3},{6,1}),
    [33]=STONE("看破护石","Critical Eye",220,{6,3},{31,1}),
    [34]=STONE("狂化护石","Berserk",210,{137,2}),
    [35]=STONE("巧击护石","Adrenaline",320,{120,2},{128,1}),
    [36]=GEM("攻击珠","Attack",2,1,1),
    [37]=GEM("达人珠","Expert",2,6,1),
    [38]=GEM("连击珠","Chain",2,131,1),
    [39]=GEM("昂扬珠","Enhancer",2,31,1),
    [40]=GEM("翔虫珠","Wirebug",2,104,1),
    [41]=GEM("合气珠","Redirection",3,122,1),
    [42]=GEM("刃鳞珠","Bladescale",2,128,1),
    [43]=GEM("反攻珠","Counter",2,120,1),
    [44]=GEM("耐绝珠","Steadfast",1,76,1),
    [45]=GEM("攻击珠II","Attack+",4,1,2),
    [46]=GEM("达人珠II","Expert+",4,6,2),
    [47]=GEM("连击珠II","Chain+",4,131,2),
    [48]=GEM("昂扬珠II","Enhancer+",4,31,2),
    [49]=GEM("翔虫珠II","Wirebug+",4,104,2),
    [50]=GEM("合气珠II","Redirection+",4,122,2),
    [51]=GEM("刃鳞珠II","Bladescale+",4,128,2),
    [52]=GEM("反攻珠II","Counter+",4,120,2),
    [53]={{"鬼激龙珠","Raging"},RAMPAGE,0,{0},3,0,0,{{HELLION,1}}}
};
#undef HOLES
#undef BLADE
#undef ARMOR
#undef STONE
#undef GEM
/* Display each part by its own name. Family labels belong to the grid. */
static const Name armor_title[25]={
    {"炎火装束【头巾】继","Kamura Legacy Head Scarf"},{"炎火装束【上衣】继","Kamura Legacy Garb"},
    {"炎火装束【手甲】继","Kamura Legacy Braces"},{"炎火装束【腰卷】继","Kamura Legacy Obi"},
    {"炎火装束【绑腿】继","Kamura Legacy Leggings"},
    {"猎人X头盔","Hunter’s Helm X"},{"猎人X铠甲","Hunter’s Mail X"},{"猎人X腕甲","Hunter’s Vambraces X"},
    {"猎人X腰甲","Hunter’s Coil X"},{"猎人X护腿","Hunter’s Greaves X"},
    {"祸铠・怨【武士盔】","Sinister Grudge Helm"},{"祸铠・怨【胸甲】","Sinister Grudge Garb"},
    {"祸铠・怨【臂甲】","Sinister Grudge Gauntlets"},{"祸铠・怨【腰具】","Sinister Grudge Tassets"},
    {"祸铠・怨【腿甲】","Sinister Grudge Greaves"},
    {"脉动钢龙强力","Risen Kushala Glare"},{"脉动钢龙逆鳞","Risen Kushala Iram"},
    {"脉动钢龙钩爪","Risen Kushala Grande"},{"脉动钢龙安稳","Risen Kushala Cocoon"},
    {"脉动钢龙踏实","Risen Kushala Crus"},
    {"混茫头盔","Chaotic Helm"},{"混茫铠甲","Chaotic Mail"},{"混茫腕甲","Chaotic Vambraces"},
    {"混茫护裙","Chaotic Faulds"},{"混茫护腿","Chaotic Greaves"}
};
typedef struct {unsigned rare,defense,sharp[7];} BladeInfo;
static const BladeInfo blades[]={
    {0,0,{0}},
    {8,0,{40,90,60,60,100,0,0}}, {10,0,{10,50,60,60,70,70,30}},
    {10,0,{40,20,100,80,80,30,50}}, {10,0,{50,40,100,80,80,0,0}},
    {10,30,{90,40,30,80,70,40,0}}
};
static unsigned rarity(unsigned key){
    const Item *item=catalog+key;
    if(item->kind==WEAPON&&key<sizeof blades/sizeof *blades)return blades[key].rare;
    if(item->family)return item->family>2?10:8;
    return 0;
}
