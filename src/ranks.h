#pragma once
/* Concise, independent descriptions. A preview skill can still be inspected
 * at every rank. Its availability is shown separately from its game effect. */
static const char *preview_rank(const Brush *b,unsigned id,unsigned i,char *out,size_t size){
    switch(id){
    case 4:snprintf(out,size,TR("存在红血时攻击力 +%u","Attack +%u with recoverable health"),5*i);break;
    case 5:snprintf(out,size,TR("异常状态下攻击力 +%u","Attack +%u under a status ailment"),(unsigned[]){0,5,10,20}[i]);break;
    case 7:snprintf(out,size,TR("物理会心伤害变为 %u%%","Raw critical damage becomes %u%%"),125+5*i);break;
    case 22:snprintf(out,size,TR("锋利度上限最多增加 %u","Extends sharpness by up to %u"),10*i);break;
    case 23:snprintf(out,size,TR("%u%% 概率不消耗锋利度","%u%% chance to preserve sharpness"),(unsigned[]){0,10,25,50}[i]);break;
    case 24:snprintf(out,size,TR("%u%% 概率不消耗弹药或瓶","%u%% chance to save ammo or coatings"),(unsigned[]){0,3,10,20}[i]);break;
    case 40:return i==1?TR("略微加快收刀","Slightly faster sheathing"):i==2?TR("加快收刀","Faster sheathing"):TR("大幅加快收刀","Greatly speeds up sheathing");
    case 43:return TR("滑走后短时间提高会心率","Gain affinity briefly after sliding");
    case 51:return i==1?TR("增加部分弹种的装填量","More ammo for some shots"):i==2?TR("增加多数弹种的装填量","More ammo for many shots"):TR("增加所有适用弹种的装填量","More ammo for all compatible shots");
    case 57:snprintf(out,size,TR("触发时所受伤害减少 %u%%","On activation, damage taken falls by %u%%"),(unsigned[]){0,15,30,50}[i]);break;
    case 58:snprintf(out,size,TR("体力回复量增加 %u%%","Health recovery +%u%%"),10*i);break;
    case 76:if(i==3)return TR("不会陷入昏厥","Prevents stun");
        snprintf(out,size,TR("昏厥时间缩短 %u%%","Stun duration reduced by %u%%"),i==1?60u:90u);break;
    case 88:snprintf(out,size,TR("部分道具持续时间 +%u%%","Certain item durations +%u%%"),(unsigned[]){0,10,25,50}[i]);break;
    case 91:snprintf(out,size,TR("体力极低时攻击 +%u%%，防御 +%u","At low health, attack +%u%% and defense +%u"),
        (unsigned[]){0,0,5,5,10,30}[i],(unsigned[]){0,50,50,100,100,0}[i]);break;
    case 101:return i==1?TR("水、冰属性攻击 +5%","Water and ice +5%"):i==2?TR("水、冰属性攻击 +10%","Water and ice +10%"):
         i==3?TR("体力自然回复可超过红血","Natural healing continues past red health"):TR("使热伤害无效","Negates heat damage");
    case 105:return i==1?TR("蹬墙耐力消耗减少 25%","Wall running uses 25% less stamina"):i==2?TR("蹬墙耐力消耗减少 50%","Wall running uses 50% less stamina"):TR("蹬墙后暂时提高攻击力","Boosts attack after wall running");
    case 106:snprintf(out,size,TR("被击飞后攻击力 +%u","Attack +%u after being knocked back"),(unsigned[]){0,10,15,25}[i]);break;
    case 108:return i==1?TR("减轻鬼火爆炸伤害","Reduces hellfire damage"):i==2?TR("提高鬼火爆炸威力","Raises hellfire damage"):
         i==3?TR("怪物发怒时缠上鬼火","Gain hellfire while a monster is enraged"):TR("怒气平息后再持续 1 分钟","Persists 1 min after rage ends");
    case 115:return i==1?TR("朱书提高攻击，苍书提高属性","Red boosts attack. Blue boosts element"):
         i==2?TR("增益与防御、耐性代价提高","Greater gains and defensive penalties"):TR("最大增益与防御、耐性代价","Maximum gains and defensive penalties");
    case 116:snprintf(out,size,TR("解除异常后攻击 +%u，属性 +%u","After recovery, attack +%u and element +%u"),
         (unsigned[]){0,12,15,18}[i],i+1);break;
    case 117:return i==1?TR("感染狂龙症，克服后会心上升","Overcome Frenzy to gain affinity"):
         i==2?TR("提高狂龙症的增益","Stronger Frenzy bonuses"):TR("延长克服后的会心增益","Longer affinity gain after recovery");
    case 130:return i==1?TR("攻击属性弱点，属性伤害 +10%","Elemental weak points take +10%"):i==2?TR("攻击属性弱点，属性伤害 +12.5%","Elemental weak points take +12.5%"):TR("攻击属性弱点，属性伤害 +15%","Elemental weak points take +15%");
    default:return TR("仅计入技能等级","Level preview only");
    }
    return out;
}
