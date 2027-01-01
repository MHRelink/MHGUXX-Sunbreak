#pragma once
/* MHGU 1.4.0 packed enemy kinds. Explicit allowlist: no guesses for
 * custom kinds, dummy actors or unclassified variants. Categories overlap. */
enum { WYVERN=1,AERIAL=2,AQUATIC=4,FANGED_BEAST=8,SMALL=16 };
static unsigned family(unsigned kind){
    if(kind>4096){
        unsigned n=kind-4096;
        return (n<=17||(n>=19&&n<=23)||(n>=25&&n<=27)||n==34||n==35||
                (n>=39&&n<=42)||(n>=44&&n<=48))?SMALL:0;
    }
    switch(kind){
    case 269:case 513:case 514:case 525:
    case 1025:case 1026:case 1031:case 1042:case 1043:case 1044:
    case 1056:case 1061:case 1069:case 1081:case 1084:case 1085:
    case 1090:case 1103:case 1104:case 1105:case 1106:case 1107:
    case 1303:case 1323:case 1343:case 1351:kind&=255;break;
    }
    switch(kind){
    case 1:case 2:case 3:case 4:case 5:case 7:case 8:case 9:case 18:
    case 32:case 37:case 42:case 77:case 79:case 81:return WYVERN|AERIAL;
    case 10:case 46:case 47:case 82:
        return WYVERN|AQUATIC;
    case 17:case 36:case 49:case 56: /* sand and magma habitats */
    case 14:case 15:case 16:case 33:case 34:case 38:case 43:case 44:
    case 45:case 55:case 57:case 63:case 80:case 85:return WYVERN;
    case 13:case 24:case 25:case 27:case 50:case 58:case 71:case 72:
    case 86:return AERIAL;
    case 19:case 20:case 66:case 67:return AQUATIC;
    case 21:case 22:case 23:case 30:case 60:case 61:case 62:case 65:
    case 83:return FANGED_BEAST;
    default:return 0;
    }
}
static unsigned target_group(unsigned effect){
    switch(effect){
    case ANTI_WYVERN:return WYVERN;
    case ANTI_AERIAL:return AERIAL;
    case ANTI_AQUATIC:return AQUATIC;
    case ANTI_SMALL:return SMALL;
    case ANTI_BEAST:return FANGED_BEAST;
    default:return 0;
    }
}
static float physical_scale(unsigned effect,unsigned kind){
    if(!(target_group(effect)&family(kind)))return 1.f;
    return effect==ANTI_SMALL?1.5f:1.05f;
}
/* Use this contact's single element, never the primary weapon slot. */
static unsigned element_column(unsigned flags){
    if(flags&0x22800f)return 0;
    switch(flags&0x2f0){
    case 0x10:return 3; /* fire */
    case 0x20:return 4; /* water */
    case 0x200:return 5; /* ice */
    case 0x40:return 6; /* thunder */
    case 0x80:return 7; /* dragon */
    default:return 0;
    }
}
static float elemental_scale(unsigned zone,unsigned crit,unsigned exploit,unsigned effect){
    if(!zone||zone>100||crit>3||exploit>3)return 1.f;
    float scale=(100+5*crit)*.01f;
    if(zone>=20)scale*=(float[]){1.f,1.1f,1.125f,1.15f}[exploit];
    if(zone>=25&&effect==ELEMBANE)scale*=1.15f;
    return scale;
}
static int positive_roll(int affinity,unsigned seed,int mixed,unsigned negative){
    unsigned draw=seed%100;
    if(mixed){
        if(draw<negative)return 0;
        affinity+=(int)negative;
    }
    return (int)draw<affinity;
}
static int will_crit(const Hunter *h,Addr actor,Addr hit,Addr target,Addr part){
    if(!(read_word(hit+48)&0x20000))return 0;
    int affinity=signed_half(hit+144)+(int)contact_bonus(h,actor,target,part);
    int mixed=gu(0x27c90c,actor,0,0,0)==1;
    unsigned neg=mixed?gu(0x27c96c,actor,0,0,0):0;
    return positive_roll(affinity,half(hit+146),mixed,neg);
}
static void scale_output(const RmHostApi *api,Addr out,float scale){
    if(scale==1.f||!out||(out&3))return;
    float v=actor_float(out);
    if(!(v>0.f&&v<100.f))return;
    v*=scale;
    api->guest_write_bytes(api,out,&v,sizeof v);
}
/* GU has rolled status already. A blade can retain its amount even
 * when the motion cleared the ailment flag. Never roll a second time. */
static float buildup_scale(unsigned rank,unsigned flags,unsigned amount){
    if(!rank||rank>3||!amount||(flags&(0x20000000u|0x2f0u)))return 1.f;
    switch(flags&0x2000fu){
    case 1:case 2:case 4:case 0x20000:
        return (float[]){1.f,1.10f,1.15f,1.20f}[rank];
    default:return 1.f;
    }
}
/* AFTER the native melee helper. It has already folded in sharpness,
 * DB stance and any hand-local bonus. These two outputs live only for
 * this contact. Never write the attack work, HP or enemy flesh table. */
static void melee_outputs(RmCallHandle *call,const RmHostApi *api,int purple){
    Hunter *h=current;
    if(!active_body(h))return;
    unsigned ce=h->stats.level[11],exploit=h->stats.level[130],effect=h->ramp;
    unsigned boost=h->stats.level[136];
    if(h->stats.level[100]<3&&!boost&&!purple&&!ce&&!exploit&&effect!=ELEMBANE&&!target_group(effect))return;
    Addr hit,target,part,actor,raw,element;
    if(api->call_arg(api,call,5,&actor)||actor!=h->actor||!owns_body(h)||
       api->call_arg(api,call,1,&hit)||!hit||read_word(hit+12)!=actor||read_byte(hit+16)||
       (read_word(hit+48)&0x21)!=0x20||
       api->call_arg(api,call,2,&target)||!target||api->call_arg(api,call,3,&part)||!part||
       api->call_arg(api,call,6,&raw)||api->call_arg(api,call,7,&element)||
       !raw||!element||raw==element)return;
    poison_contact(h,target,hit);
    float factor=target_group(effect)?physical_scale(effect,half(target+46576)):1.f;
    if(boost)factor*=buildup_scale(boost,read_word(hit+72),half(hit+80));
    scale_output(api,raw,factor);
    if(!purple&&!ce&&!exploit&&effect!=ELEMBANE)return;
    unsigned column=element_column(read_word(hit+72));
    if(!column||!half(hit+80))return;
    Addr row=gu(0xbab60,target,read_byte(part+6),0,0);
    unsigned zone=row?read_byte(row+column):0;
    /* GU consumes the element multiplier before rolling affinity. Use
     * the exact same signed input, hand, seed and local bonuses as the
     * upcoming physical roll. Never force a crit or advance the RNG. */
    if(ce&&(gu(0x2864c4,actor,149,0,0)||!will_crit(h,actor,hit,target,part)))ce=0;
    /* GU already uses 1.39 raw. Correct purple element once, using
     * the colour before this contact spent its sharpness. */
    scale_output(api,element,elemental_scale(zone,ce,exploit,effect)*(purple?1.25f/1.20f:1.f));
}
