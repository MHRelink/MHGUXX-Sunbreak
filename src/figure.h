#pragma once
/* Original articulated plate mannequin. No read or write of GU appearance.
 * Its five materials are deliberately keyed to the preview, never the save. */
typedef struct {Ink shade,base,lit,trim;} Finish;
static Finish finish(const Outfit *o,unsigned part){
    static const Finish metals[]={
        {DARK,DIM,CREAM,GOLD},
        {0x18233cffu,0x3c526fffU,0x7d98b8ffu,0xd76b43ffu},
        {0x40231fffu,0x87543affu,0xc69664ffu,0xe8e0b4ffu},
        {0x2f1438ffu,0x633573ffu,0xad69bdffu,0xff643affu},
        {0x172732ffu,0x617b88ffu,0xbad6daffu,0x68ecefffU},
        {0x261c2bffu,0x633846ffu,0xc0997effu,0xe9bb60ffu}
    };
    return metals[catalog[o->part[part]].family];
}
static void panel_half(const Brush *b,const Outfit *o,float x,float y,float side,unsigned part){
    Finish crown=finish(o,HEAD),coat=finish(o,CHEST),arm=finish(o,ARMS),
           skirt=finish(o,WAIST),boot=finish(o,LEGS);
#define FACE(a,c,d,e,f,g,ink) tri(b,x+side*(a),y+(c),x+side*(d),y+(e),x+side*(f),y+(g),ink)
#define QUAD(a,c,d,e,f,g,h,i,ink) do{FACE(a,c,d,e,f,g,ink);FACE(a,c,f,g,h,i,ink);}while(0)
    Ink leather=0x241e21ffu,cloth=0x3d3540ffu,brass=0xd49b53ffu;
    /* Sabatons, fitted greaves, knees and a stack of thigh lames. */
    if(!part||part==LEGS){
        QUAD(9,306,65,281,77,389,28,399,leather);
        QUAD(20,302,52,302,45,395,32,402,cloth);
        QUAD(32,416,86,403,84,515,53,523,boot.shade);
        QUAD(46,413,82,409,67,449,60,492,boot.base);
        FACE(48,432,67,445,60,492,boot.lit);
        QUAD(52,503,84,496,95,528,45,534,boot.base);
        QUAD(47,523,80,516,112,544,44,542,boot.shade);
        QUAD(46,529,81,522,106,538,44,537,boot.base);
        FACE(46,529,82,522,64,532,boot.lit);
        QUAD(44,538,109,540,114,548,44,548,leather);
        for(int j=0;j<3;j++){
            int t=454+16*j;
            QUAD(51,t,84,t-10,83,t-5,52,t+6,j==2?brass:boot.shade);
            FACE(51,t,84,t-10,62,t+1,j==2?GOLD:boot.lit);
        }
        QUAD(22,371,81,363,88,413,56,446,boot.base);
        FACE(22,371,58,389,56,446,boot.shade);
        FACE(58,389,81,363,56,446,boot.lit);
        FACE(22,371,58,389,50,374,boot.trim);
        FACE(81,363,58,389,50,374,brass);
        lozenge(b,x+side*58,y+398,9,14,brass);
        lozenge(b,x+side*58,y+398,5,9,boot.trim);
    }
    /* Split tabard and segmented tassets. */
    if(!part||part==WAIST){
        QUAD(0,255,51,246,103,344,26,331,skirt.shade);
        for(int j=0;j<3;j++){
            float q=20*j,t=269+q;
            QUAD(23,t-4,61+q*.48f,t-20,78+q*.52f,t+11,25+q*.3f,t+21,skirt.base);
            FACE(24,t,62+q*.48f,t-20,37+q*.3f,t+10,skirt.lit);
            QUAD(24+q*.3f,t+16,78+q*.52f,t+6,78+q*.52f,t+11,25+q*.3f,t+21,j==2?brass:skirt.shade);
        }
        QUAD(0,263,33,264,21,340,0,363,skirt.trim);
        QUAD(0,269,28,264,17,337,0,356,skirt.shade);
        FACE(0,283,20,289,0,329,skirt.base);
        FACE(0,301,10,290,0,313,GOLD);
    }
    /* Elbows, outer vambraces and gloves. */
    if(!part||part==ARMS){
        QUAD(66,138,107,137,121,219,84,229,leather);
        for(int j=0;j<4;j++){
            int t=160+12*j;
            QUAD(78+j*2,t,110+j*2,t-7,113+j*2,t-1,79+j*2,t+6,cloth);
        }
        QUAD(82,192,135,224,110,282,92,272,arm.shade);
        QUAD(87,196,129,216,113,270,93,262,arm.base);
        FACE(96,204,126,219,105,257,arm.lit);
        QUAD(89,211,105,221,99,249,89,243,arm.shade);
        QUAD(89,249,123,261,116,271,90,259,brass);
        QUAD(90,259,115,266,118,296,92,305,leather);
        QUAD(92,266,115,271,119,287,94,287,arm.base);
        for(int i=0;i<3;i++)FACE(95+8*i,287,100+8*i,288,98+8*i,303,arm.lit);
    }
    /* Breastplate, faulds and clasp. */
    if(!part||part==CHEST){
        QUAD(0,67,86,90,48,252,0,271,coat.shade);
        for(int i=0;i<4;i++){
            float w=64-i*4,t=175+21*i;
            QUAD(0,t-23,w,t-37,w-4,t-2,0,t+24,coat.base);
            FACE(0,t-12,w-4,t-2,0,t+21,coat.lit);
            FACE(0,t+17,w-4,t-3,0,t+25,coat.shade);
        }
        QUAD(0,137,56,84,84,150,0,187,coat.base);
        FACE(0,136,62,91,16,154,coat.lit);
        FACE(0,184,16,154,81,150,coat.shade);
        FACE(0,191,80,146,68,161,brass);
        QUAD(0,237,55,222,60,248,0,265,leather);
        QUAD(0,243,56,227,57,233,0,249,skirt.trim);
        FACE(0,232,19,247,0,268,brass);
        FACE(0,239,12,247,0,260,skirt.lit);
    }
    /* Pauldrons and collar. */
    if(!part||part==CHEST||part==ARMS){
        for(int i=2;i>=0;i--){
            int t=81+i*24,w=111+i*8;
            QUAD(43+i*12,t,89+i*7,t+2,w,t+38,67+i*5,t+48,arm.shade);
            FACE(44+i*12,t+1,89+i*7,t+2,69+i*5,t+41,arm.lit);
            FACE(69+i*5,t+41,89+i*7,t+2,w,t+33,arm.base);
            QUAD(67+i*5,t+39,w,t+31,w,t+36,67+i*5,t+44,i==0?brass:arm.trim);
            disc(b,x+side*(81+i*6),y+t+28,3,GOLD);
        }
    }
    if(!part||part==CHEST){
        QUAD(0,62,62,76,54,110,0,143,coat.trim);
        FACE(0,82,62,76,0,119,coat.shade);
        FACE(0,134,57,99,0,146,brass);
    }
    /* Visor and swept crest. */
    if(!part||part==HEAD){
        QUAD(0,0,37,19,29,77,0,100,crown.base);
        FACE(0,0,37,19,0,38,crown.lit);
        FACE(0,31,39,24,0,48,crown.shade);
        QUAD(0,44,35,30,26,62,0,78,0x11121affu);
        FACE(4,50,30,41,9,56,ACTIVE);
        FACE(0,59,23,68,0,100,crown.shade);
        FACE(0,59,12,80,0,97,crown.lit);
        QUAD(18,54,37,33,43,82,29,72,crown.lit);
        FACE(18,54,44,80,28,95,crown.shade);
        FACE(0,42,40,18,25,36,brass);
        FACE(4,39,39,22,70,-19,crown.trim);
        FACE(4,39,30,16,70,-19,GOLD);
        FACE(0,-9,7,13,0,38,brass);
    }
#undef QUAD
#undef FACE
}
/* Draw the individual pieces with the same materials as the worn set.
 * Recenter at the middle of the preview window before magnification. */
static void armor_piece(const Brush *b,float x,float y,float scale,unsigned key){
    unsigned part=catalog[key].kind;
    if(part<HEAD||part>LEGS)return;
    static const float mid[]={0,40,164,193,301,414};
    static const float zoom[]={0,1.62f,1.05f,.9f,1.48f,.78f};
    float k=zoom[part]*scale;
    Brush local=*b;
    local.x+=x*b->k;local.y+=y*b->k;local.k*=k;
    Outfit set={0};
    for(unsigned i=HEAD;i<=LEGS;i++)set.part[i]=(uint8_t)(key+i-part);
    for(int i=0;i<2;i++){
        float side=i?1:-1;
        panel_half(&local,&set,part==ARMS?-side*37:0,-mid[part],side,part);
    }
    if(part==CHEST){
        lozenge(&local,0,-37,17,21,0x543725ffu);
        lozenge(&local,0,-37,13,16,GOLD);
        lozenge(&local,0,-37,8,11,hue(key));
    }
}
#include "model.h"
static void mannequin(const Brush *b,const Preview *v){
    window_frame(b,24,148,450,783,0);
    fill(b,36,181,426,717,0x000000ffu);
    for(int i=0;i<2;i++){
        float y=i?894:160;
        fill(b,45,y,407,24,0x11162dffu);
        for(int j=0;j<14;j++){
            lozenge(b,62+j*28,y+12,8,8,0x26314bffu);
            lozenge(b,62+j*28,y+12,4,4,0x12152affu);
        }
    }
    spin_preview(b,v);
}
