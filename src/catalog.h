/* A+ has no weapon or armor inventory. The only persistent keys here are
 * accessory designs. GU rows are copied into Piece values on the game thread. */
#pragma once
enum { WEAPON, HEAD, CHEST, ARMS, WAIST, LEGS, CHARM, JEWEL, RAMPAGE, KIND_COUNT };
enum { PARTS=7, SOCKETS=3, CAPACITY=24, SKILLS=149, SETS=8, HELLION=148 };
typedef struct { const char *zh,*en; } Name;
typedef struct { Name name; uint8_t cap; } Skill;
typedef struct { uint8_t id, level; } Grant;
static const uint8_t blade_skill[SB_LEVELS]={HELLION,31,131,120,128,138,137,145,104,122};
static const Skill skills[SKILLS]={
    [1]={{"攻击","Attack Boost"},7}, [2]={{"挑战者","Agitator"},5},
    [3]={{"无伤","Peak Performance"},3}, [4]={{"怨恨","Resentment"},5},
    [5]={{"死里逃生","Resuscitate"},3}, [6]={{"看破","Critical Eye"},7},
    [7]={{"超会心","Critical Boost"},3}, [8]={{"弱点特效","Weakness Exploit"},3},
    [9]={{"力量解放","Latent Power"},5}, [11]={{"会心击【属性】","Critical Element"},3},
    [12]={{"达人艺","Master's Touch"},3},
    [13]={{"火属性攻击强化","Fire Attack"},5}, [14]={{"水属性攻击强化","Water Attack"},5},
    [15]={{"冰属性攻击强化","Ice Attack"},5}, [16]={{"雷属性攻击强化","Thunder Attack"},5},
    [17]={{"龙属性攻击强化","Dragon Attack"},5},
    [22]={{"匠","Handicraft"},5}, [23]={{"利刃","Razor Sharp"},3},
    [24]={{"弹丸节约","Spare Shot"},3}, [25]={{"刚刃打磨","Protective Polish"},3},
    [26]={{"心眼","Mind's Eye"},3}, [28]={{"钝器能手","Bludgeoner"},3},
    [30]={{"集中","Focus"},3}, [31]={{"强化持续","Power Prolonger"},3},
    [32]={{"跑者","Marathon Runner"},3}, [33]={{"体术","Constitution"},5},
    [34]={{"耐力急速回复","Stamina Surge"},3}, [35]={{"防御性能","Guard"},5},
    [36]={{"防御强化","Guard Up"},3}, [38]={{"拔刀术【技】","Critical Draw"},3},
    [39]={{"拔刀术【力】","Punishing Draw"},3}, [40]={{"纳刀术","Quick Sheathe"},3},
    [41]={{"击晕术","Slugger"},3}, [42]={{"夺取耐力","Stamina Thief"},3},
    [43]={{"滑走强化","Affinity Sliding"},1}, [51]={{"装填扩充","Ammo Up"},3},
    [56]={{"防御","Defense Boost"},7}, [57]={{"精灵加护","Divine Blessing"},3},
    [58]={{"体力回复量提升","Recovery Up"},3}, [59]={{"回复速度","Recovery Speed"},3},
    [60]={{"快吃","Speed Eating"},3}, [61]={{"耳塞","Earplugs"},5},
    [62]={{"风压耐性","Windproof"},3}, [63]={{"耐震","Tremor Resistance"},3},
    [64]={{"泡沫之舞","Bubbly Dance"},3}, [65]={{"回避性能","Evade Window"},5},
    [66]={{"回避距离提升","Evade Extender"},3}, [67]={{"火耐性","Fire Resistance"},3},
    [68]={{"水耐性","Water Resistance"},3}, [69]={{"冰耐性","Ice Resistance"},3},
    [70]={{"雷耐性","Thunder Resistance"},3}, [71]={{"龙耐性","Dragon Resistance"},3},
    [72]={{"属性异常状态的耐性","Blight Resistance"},3}, [73]={{"毒耐性","Poison Resistance"},3},
    [74]={{"麻痹耐性","Paralysis Resistance"},3}, [75]={{"睡眠耐性","Sleep Resistance"},3},
    [76]={{"昏厥耐性","Stun Resistance"},3}, [77]={{"泥雪耐性","Muck Resistance"},2},
    [81]={{"破坏王","Partbreaker"},3}, [82]={{"捕获名人","Capture Master"},1},
    [84]={{"幸运","Good Luck"},3}, [85]={{"砥石使用高速化","Speed Sharpening"},3},
    [86]={{"炸弹客","Bombardier"},3}, [87]={{"最爱蘑菇","Mushroomancer"},3},
    [88]={{"道具使用强化","Item Prolonger"},3}, [89]={{"广域化","Wide-Range"},5},
    [90]={{"满足感","Free Meal"},3}, [91]={{"火场怪力","Heroics"},5},
    [92]={{"不屈","Fortify"},1}, [96]={{"饥饿耐性","Hunger Resistance"},3},
    [103]={{"龙气活性","Dragonheart"},5}, [104]={{"翔虫使","Wirebug Whisperer"},3},
    [105]={{"墙面移动","Wall Runner"},3}, [106]={{"逆袭","Counterstrike"},3},
    [108]={{"鬼火缠","Hellfire Cloak"},4}, [115]={{"业铠【修罗】","Mail of Hellfire"},3},
    [116]={{"因祸得福","Coalescence"},3}, [117]={{"狂龙症【蚀】","Bloodlust"},3},
    [120]={{"巧击","Adrenaline Rush"},3}, [122]={{"合气","Redirection"},2},
    [128]={{"刃鳞打磨","Bladescale Hone"},3}, [130]={{"弱点特效【属性】","Element Exploit"},3},
    [131]={{"连击","Burst"},3}, [132]={{"毅力","Guts"},3}, [137]={{"狂化","Berserk"},2},
    [138]={{"风绕","Wind Mantle"},3}, [145]={{"奋斗","Strife"},3},
    [HELLION]={{"鬼人激化","Hellion"},1},
};
/* Requiring a GU jewel in the item box unlocks a design without spending
 * a save item. One copy of a design occupies one socket in an active build. */
enum { WATER, SUN, SPIRIT, LAVA, MATERIALS };
static const Name materials[MATERIALS]={
    {"水光原珠","Aquaglow Jewel"},{"阳翔原珠","Sunspire Jewel"},
    {"修罗原珠","Mystery Jewel"},{"琉璃原珠","Lazurite Jewel"}
};
typedef struct {
    Name name;
    uint8_t kind,material,limit,special,hole[3];
    Grant skill;
    uint32_t source; /* local validation only, never an allocation in GU */
} Item;
#define CH(z,e,m,a,b,c,i,v) {{z,e},CHARM,m,1,0,{a,b,c},{i,v},10}
#define JE(z,e,m,id,s,i,v) {{z,e},JEWEL,m,3,s,{0},{i,v},id}
static const Item catalog[CAPACITY]={
    /* Fixed MOD rolls selected from melding pattern 10 and its slot table.
     * These names describe the rolls, not unique drops from Rise. */
    [1]=CH("翔虫使护石","Wirebug Talisman",WATER,2,1,0,104,3),
    [2]=CH("连击护石","Burst Talisman",SUN,3,1,0,131,2),
    [3]=CH("风绕护石","Wind Mantle Talisman",SPIRIT,3,2,0,138,2),
    [4]=CH("狂化护石","Berserk Talisman",LAVA,2,1,0,137,2),
    [5]=CH("奋斗护石","Strife Talisman",LAVA,4,1,0,145,2),
    [6]=JE("翔虫珠","Wirebug Jewel",WATER,104,2,104,1),
    [7]=JE("连击珠","Chain Jewel",SUN,217,2,131,1),
    [8]=JE("合气珠","Redirection Jewel",SUN,218,3,122,1),
    [9]=JE("反攻珠","Counterattack Jewel",SPIRIT,227,2,120,1),
    [10]=JE("刃鳞珠","Bladescale Jewel",SPIRIT,215,2,128,1),
    [11]=JE("昂扬珠","Enhancer Jewel",WATER,31,2,31,1),
    [12]=JE("攻击珠II","Attack Jewel+",LAVA,167,4,1,2),
    [13]=JE("达人珠II","Expert Jewel+",LAVA,168,4,6,2),
    [14]=JE("连击珠II","Chain Jewel+",LAVA,253,4,131,2),
    [15]=JE("合气珠II","Redirection Jewel+",LAVA,246,4,122,2),
    [16]={{"鬼激龙珠","Raging Jewel"},RAMPAGE,LAVA,1,3,{0},{HELLION,1},1048580}
};
#undef JE
#undef CH
static int known(unsigned k){return k&&k<CAPACITY&&catalog[k].limit;}
static int fits(unsigned k,unsigned rank,unsigned kind){
    return !k||(known(k)&&catalog[k].kind==kind&&catalog[k].special<=rank);
}
