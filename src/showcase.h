#pragma once
/* Inventory illustrations. Each face is a polygon in the blade's own
 * coordinates. No capture, model, texture pack or external renderer. */
typedef struct {float x,y,s,hand;} Mount;
static void facet(const Brush *b,const Mount *m,float a,float h,float c,float i,
                  float d,float j,Ink tone){
    float x=m->x,y=m->y,u=m->s*m->hand,v=m->s;
    tri(b,x+u*(.78f*a+.63f*h),y+v*(.78f*h-.63f*a),
          x+u*(.78f*c+.63f*i),y+v*(.78f*i-.63f*c),
          x+u*(.78f*d+.63f*j),y+v*(.78f*j-.63f*d),tone);
}
static void strip(const Brush *b,const Mount *m,float a,float l,float h,float z,float k,
                  float n,Ink tone){
    facet(b,m,a,l,z,k,z,n,tone);facet(b,m,a,l,z,n,a,h,tone);
}
static void short_sword(const Brush *b,const Mount *m,unsigned id){
    static const float widths[]={0,21,26,15,39,34};
    static const float rakes[]={0,-19,-27,-48,7,18};
    Ink metal=0xd0e0e7ffu,steel=0x7091a7ffu,spine=0x344665ffu,edge=0xfffbe8ffu;
    Ink leather=id==3?0x67507dffu:id==4?0x426d6cffu:0xa03835ffu;
    Ink gem=hue(id);
    if(id==3){metal=0x9898caffu;steel=0x58517affu;spine=0x282643ffu;}
    if(id==4){metal=0x99a3a2ffu;steel=0x667973ffu;spine=0x35443dffu;}
    if(id==5){metal=0xe5c698ffu;steel=0x9f714bffu;spine=0x5b3531ffu;}
    float width=widths[id],rake=rakes[id],tip=id>=4?134:168;
    float heel=-50,neck=id==3?93:110,center=rake*.34f;
    /* Dark spine, light central ridge and a second grind along the edge. */
    strip(b,m,heel,-width-4,width+5,neck,center-width-3,center+width+5,DARK);
    facet(b,m,neck,center-width-3,neck,center+width+5,tip+7,rake-3,DARK);
    strip(b,m,heel,-width,width,neck,center-width,center+width,steel);
    strip(b,m,heel,-width,-width*.33f,neck,center-width,center-3,spine);
    strip(b,m,heel,-width+1,-width+3,neck,center-width,center-width+2,metal);
    strip(b,m,heel,-width*.33f,width*.53f,neck,center-3,center+width*.53f,metal);
    facet(b,m,neck,center-width,neck,center-3,tip,rake,spine);
    facet(b,m,neck,center-3,neck,center+width,tip,rake,steel);
    facet(b,m,neck,center-3,neck,center+width*.53f,tip,rake,metal);
    strip(b,m,heel,width-5,width,neck,center+width-4,center+width,edge);
    facet(b,m,neck,center+width-4,neck,center+width,tip,rake,edge);
    facet(b,m,heel+14,-width*.25f,neck,center-3,neck-62,center+5,0xffffffbbu);
    facet(b,m,22,-width+3,81,center-width+5,44,-width*.42f,gem);
    if(id==2||id==5)for(int i=0;i<4;i++){
        float a=2+22*i;
        facet(b,m,a,-width+center*.5f,a+16,-width+center*.6f,a+29,-width-15+center*.6f,BRASS);
    }
    if(id==4){
        for(unsigned j=0;j<4;j++){
            float h=-19.f+28.f*j;
            strip(b,m,h,-30,-22,h+14,-23,-14,0x28362dffu);
            strip(b,m,h,-28,-24,h+10,-23,-18,0x98c4a9ffu);
        }
    }
    /* Cloth wrap, flared brass quillons and a separately faceted pommel. */
    strip(b,m,-153,-14,14,heel,-15,15,DARK);
    strip(b,m,-151,-10,10,heel,-11,11,leather);
    for(int i=0;i<6;i++){
        float a=-142+13*i;
        facet(b,m,a,-9,a+14,0,a,9,0x251f32ffu);
        facet(b,m,a,-9,a+3,-9,a+14,0,GOLD);
        facet(b,m,a,9,a+3,9,a+14,0,BRASS);
    }
    strip(b,m,-154,-15,15,-144,-12,12,BRASS);
    strip(b,m,-152,-14,14,-149,-14,14,GOLD);
    strip(b,m,-77,-14,14,-61,-16,16,BRASS);
    strip(b,m,-70,-15,15,-65,-15,15,GOLD);
    float h=width+15;
    strip(b,m,-63,-h,h,-48,-h+2,h-2,DARK);
    strip(b,m,-60,3-h,h-3,-51,5-h,h-5,BRASS);
    strip(b,m,-56,3-h,h-3,-52,4-h,h-4,GOLD);
    facet(b,m,-62,0,-47,-width,-26,0,0xfbe2afffu);
    facet(b,m,-62,0,-47,width,-26,0,0xb38450ffu);
    facet(b,m,-58,0,-46,-10,-34,0,gem);
    facet(b,m,-58,0,-46,10,-34,0,spine);
    facet(b,m,-67,-h+1,-46,-h+2,-40,-h-12,GOLD);
    facet(b,m,-67,h-1,-46,h-2,-40,h+12,GOLD);
}
static void pendant(const Brush *b,float x,float y,float z,unsigned id){
    Ink tone=hue(id);
    Ink shadow=((tone&0xfefefe00u)>>1)|255;
    int stone=catalog[id].kind==CHARM;
    if(stone){
        for(unsigned j=0;j<2;j++){
            float u=j?1:-1;
            tri(b,x+u*59*z,y-111*z,x+u*45*z,y-111*z,x,y-41*z,BRASS);
            tri(b,x+u*15*z,y+34*z,x+u*38*z,y+108*z,x+u*4*z,y+96*z,0xba3933ffu);
        }
        disc(b,x,y-54*z,21*z,GOLD);disc(b,x,y-54*z,14*z,DARK);
        disc(b,x,y-54*z,8*z,BRASS);
    }
    float w=stone?58*z:80*z;
    lozenge(b,x,y,w+13*z,w+17*z,0x573f2affu);
    lozenge(b,x,y,w+9*z,w+13*z,GOLD);
    lozenge(b,x,y,w+5*z,w+8*z,DARK);
    lozenge(b,x,y,w,w,tone);
    tri(b,x-w,y,x,y-w,x-.27f*w,y-.29f*w,CREAM);
    tri(b,x+w,y,x,y-w,x+.33f*w,y+.21f*w,shadow);
    tri(b,x+w,y,x,y+w,x+.33f*w,y+.21f*w,0x161a3388u);
    tri(b,x-w,y,x,y+w,x-.27f*w,y-.29f*w,shadow);
    tri(b,x+.33f*w,y+.21f*w,x,y+w,x-.27f*w,y-.29f*w,0x1918327bu);
    lozenge(b,x-.14f*w,y-.32f*w,4*z,17*z,CREAM);
    lozenge(b,x-.14f*w,y-.32f*w,13*z,3*z,CREAM);
}
static void armor_piece(const Brush *,float,float,float,unsigned);
static void showcase(const Brush *b,float x,float y,float scale,unsigned key){
    if(catalog[key].kind==WEAPON&&key>=1&&key<=5){
        for(int i=0;i<2;i++){
            Mount m={x,y+8*scale,scale,i?1:-1};
            short_sword(b,&m,key);
        }
    }else if(catalog[key].kind>=CHARM)pendant(b,x,y,scale,key);
    else if(known(key))armor_piece(b,x,y,scale,key);
}
