#pragma once
/* Original solid preview. Coordinates in a local, y-down space. Each visible
 * triangle goes through the RM HUD callback. Neither the live hunter nor the
 * equipment record is used as a drawing surface. */
#include <math.h>
#include <stdlib.h>
typedef struct {float x,y,z;} V3;
typedef struct {V3 a,b,c; Ink ink; float depth;} Face;
enum { MAX_FACES=1800 };
typedef struct {
    float sn,cs,pitch,cp;
    int count;
    Face faces[MAX_FACES];
} Stage;
static V3 vertex(float x,float y,float z){return (V3){x,y,z};}
static V3 project(const Stage *s,V3 p){
    float x=p.x*s->cs+p.z*s->sn,z=p.z*s->cs-p.x*s->sn,y=p.y-264;
    float d=z*s->cp-y*s->pitch,r=1960/(1960-d);
    return vertex(249+x*r,548+(y*s->cp+z*s->pitch)*r,d);
}
static Ink reflectance(Ink c,float value){
    unsigned r=(unsigned)((c>>24)*value);
    unsigned g=(unsigned)(((c>>16)&255)*value);
    unsigned b=(unsigned)(((c>>8)&255)*value);
    return (r>255?255:r)<<24|(g>255?255:g)<<16|(b>255?255:b)<<8|255u;
}
static void face(Stage *s,V3 a,V3 b,V3 c,Ink ink,int both){
    a=project(s,a);b=project(s,b);c=project(s,c);
    V3 u={b.x-a.x,b.y-a.y,b.z-a.z},v={c.x-a.x,c.y-a.y,c.z-a.z};
    float nz=u.x*v.y-u.y*v.x;
    if((!both&&nz<=0)||fabsf(nz)<.06f||s->count==MAX_FACES)return;
    float nx=u.y*v.z-u.z*v.y,ny=u.z*v.x-u.x*v.z;
    float q=1/sqrtf(nx*nx+ny*ny+nz*nz);
    float light=(nz<0?-q:q)*(-.42f*nx-.56f*ny+.71f*nz);
    float value=.59f+.56f*(light>0?light:0)+.32f*(light>.91f?(light-.91f)*11:0);
    s->faces[s->count++]=(Face){a,b,c,reflectance(ink,value),(a.z+b.z+c.z)/3};
}
static int by_depth(const void *a,const void *b){
    float d=((const Face *)a)->depth-((const Face *)b)->depth;
    return (d>0)-(d<0);
}
typedef struct {float x,y,z,w,r;} Ring;
static V3 rim(Ring r,int i){
    static const float n[]={0,.707107f,1,.707107f,0,-.707107f,-1,-.707107f};
    return vertex(r.x+r.w*n[i&7],r.y,r.z+r.r*n[(i+2)&7]);
}
/* Adjacent rings form a closed plate. The rear half gets a darker finish. */
static void plate(Stage *s,Ring a,Ring b,Ink color){
    V3 top=vertex(a.x,a.y,a.z),bottom=vertex(b.x,b.y,b.z);
    for(int i=0;i<8;i++){
        V3 p=rim(a,i),q=rim(a,i+1),u=rim(b,i),v=rim(b,i+1);
        Ink tone=i>1&&i<6?reflectance(color,.82f):color;
        face(s,p,q,v,tone,0);face(s,p,v,u,tone,0);
        face(s,top,q,p,color,0);face(s,bottom,u,v,color,0);
    }
}
static void fold(Stage *s,V3 a,V3 b,V3 ridge,V3 tip,Ink edge_ink,Ink center){
    face(s,a,b,ridge,edge_ink,1);
    face(s,a,ridge,tip,center,1);
    face(s,b,tip,ridge,edge_ink,1);
    face(s,b,a,tip,reflectance(center,.61f),1);
}
/* Blades are solids with a separate cutting edge, central ridge and guard.
 * Drawn and sheathed poses use different anchors on the same hunter. */
static void twin(Stage *s,float side,unsigned id,int drawn){
    if(!id||id>5)return;
    static const Ink enamel[]={0,0x62a1c7ffu,0x9be4d9ffu,0x7349b4ffu,0xdf6c48ffu,0xc2ac6effu};
    static const Ink steel[]={0,0xa3bbd5ffu,0xcbdfecffu,0x535576ffu,0x5b6678ffu,0x9c8070ffu};
    Ink gem=enamel[id],body=steel[id];
    float length=id==4?1.08f:id==3?.97f:1;
    float width=id==4||id==5?1.28f:1;
    V3 origin=drawn?vertex(side*130,270,34):vertex(side*106,61,-68+side*13);
    V3 axis=drawn?vertex(.055f*side,.943f,.325f):vertex(-side*.636f,.774f,0);
    V3 cross=drawn?vertex(.88f*side,-.2f,.43f):vertex(.774f*side,.636f,0);
    V3 normal=drawn?vertex(-.47f*side,-.26f,.84f):vertex(0,0,1);
#define P(t,u,v) vertex(origin.x+axis.x*(t)+cross.x*(u)+normal.x*(v), \
                         origin.y+axis.y*(t)+cross.y*(u)+normal.y*(v), \
                         origin.z+axis.z*(t)+cross.z*(u)+normal.z*(v))
    for(int j=0;j<2;j++){
        float z=j?1:-1;
        for(int i=0;i<6;i++){
            float y=i*9-32;
            V3 a=P(y,-6,0),b=P(y,6,0),c=P(y+9,6,0),d=P(y+9,-6,0);
            Ink h=i==0||i==5?BRASS:0x503646ffu;
            face(s,a,b,P(y+4,0,7*z),h,1);face(s,b,c,P(y+4,0,7*z),h,1);
            face(s,c,d,P(y+4,0,7*z),gem,1);face(s,d,a,P(y+4,0,7*z),h,1);
        }
        fold(s,P(17,0,0),P(25,0,z*10),P(21,17*z,0),P(10,34*z,0),BRASS,GOLD);
        float w=width*16,t=214*length;
        V3 ridge=P(119,1,z*11),tip=P(t,15*width,0);
        face(s,P(22,-w,0),P(22,w,0),ridge,body,1);
        face(s,P(22,-w,0),ridge,P(136,-w,0),body,1);
        face(s,P(136,-w,0),ridge,tip,body,1);
        face(s,P(22,w,0),P(156,w,0),ridge,CREAM,1);
        face(s,P(156,w,0),tip,ridge,CREAM,1);
        face(s,P(30,0,9*z),P(60,-w+4,7*z),P(100,-4,11*z),gem,1);
        if(id==3||id==4)for(int i=0;i<4;i++){
            float y=48+21*i;
            face(s,P(y,-w+1,0),P(y+15,-w+1,0),P(y+23,-w-12,z*3),gem,1);
        }
    }
#undef P
}
static int family_of(const Outfit *o,unsigned part){return catalog[o->part[part]].family;}
static void suit_mesh(Stage *s,const Outfit *o,int drawn){
    const Ink dark=0x28232fffU,liner=0x453643ffu,chain=0x777281ffu;
    Finish head=finish(o,HEAD),body=finish(o,CHEST),bracer=finish(o,ARMS),
           belt=finish(o,WAIST),shin=finish(o,LEGS);
    int helm=family_of(o,HEAD),coat=family_of(o,CHEST);
#define BAND(x,y,z,w,r,X,Y,Z,W,R,c) plate(s,(Ring){x,y,z,w,r},(Ring){X,Y,Z,W,R},(c))
    /* Backplate, tunic, articulated breastplate and collar. */
    BAND(0,70,-5,27,23, 0,106,-4,42,34,dark);
    BAND(0,87,-7,62,37, 0,164,-5,71,40,body.shade);
    BAND(0,151,-4,64,44, 0,233,1,46,32,liner);
    BAND(0,92,0,74,42, 0,129,4,83,52,body.lit);
    BAND(0,129,4,83,52, 0,163,2,70,48,body.base);
    for(int i=0;i<3;i++){
        float r=69-6*i,y=159+18*i;
        BAND(0,y,0,r,48-i*3, 0,y+20,1,r-5,42-i*3,body.base);
        BAND(0,y-1,0,r+1,49-i*3, 0,y+3,1,r,48-i*3,i?body.shade:body.trim);
    }
    BAND(0,208,0,55,39, 0,233,0,59,43,belt.shade);
    BAND(0,213,0,57,41, 0,226,0,59,43,belt.trim);
    BAND(0,229,0,61,44, 0,273,0,75,46,dark);
    for(int j=0;j<2;j++){
        float h=j?1:-1;
        float l=h*(j?72:68),ankle=h*(j?83:72),z=j?-22:23;
#define A(x,y,z) vertex((x)*h,y,z)
        /* Front and back chevrons. */
        fold(s,A(0,115,58),A(0,164,53),A(56,130,43),A(82,89,16),body.trim,body.base);
        fold(s,A(0,104,-52),A(0,188,-48),A(47,145,-43),A(80,90,-26),body.lit,body.shade);
        fold(s,A(0,107,62),A(0,148,64),A(15,129,69),A(1,131,72),GOLD,
             o->part[CHARM]?hue(o->part[CHARM]):body.trim);
        /* Tassets and boots follow the two different leg angles. */
        BAND(39*h,235,0,32,35, l*.92f,358,z*.7f,26,26,dark);
        for(int i=0;i<3;i++){
            float q=36+4*i, y=227+20*i;
            BAND(h*q,y,0,q,46, h*(q+4),y+34,0,q+3,51,belt.base);
            BAND(h*(q+3),y+24,0,q+4,51, h*(q+4),y+30,0,q+5,53,i==2?belt.trim:belt.lit);
        }
        fold(s,A(10,229,44),A(50,230,37),A(33,278,60),A(22,320,48),belt.shade,belt.trim);
        BAND(l*.91f,313,z*.64f,28,29, l,369,z,27,28,liner);
        BAND(l,355,z,30,28, ankle,492,z-17,19,23,shin.shade);
        BAND(l,373,z,32,35, ankle,481,z-17,22,26,shin.base);
        BAND(l,348,z+5,25,27, l,368,z+8,32,33,shin.lit);
        fold(s,vertex(l-26,363,z+28),vertex(l+26,363,z+28),vertex(l,351,z+46),
             vertex(l,404,z+28),shin.trim,shin.lit);
        fold(s,vertex(l-21,398,z+23),vertex(l+21,398,z+23),vertex(l,413,z+28),
             vertex(ankle,479,z+15),shin.lit,shin.base);
        for(int i=0;i<2;i++){
            float t=i*.48f+.26f,x=l*(1-t)+ankle*t;
            BAND(x,370+t*109,z-t*17,32-9*t,37-10*t,x,377+t*109,z-t*17,31-9*t,36-10*t,shin.trim);
        }
        BAND(ankle,474,z-15,23,26, ankle+3*h,516,z,26,42,shin.base);
        BAND(ankle+4*h,508,z+4,26,43, ankle+9*h,536,z+16,30,55,shin.lit);
        BAND(ankle+9*h,534,z+16,31,55, ankle+9*h,545,z+16,31,55,dark);
        /* Pauldrons, arm guards and curled gauntlets. */
        float size=coat==2?31:coat==5?48:39;
        BAND(h*83,111,-4,30,36, h*110,196,4,20,22,liner);
        BAND(h*82,81,-7,size*.74f,29, h*91,111,-6,size,48,body.lit);
        for(int i=0;i<3;i++){
            float x=90+6*i,y=108+i*17,w=size-4*i;
            BAND(h*x,y,-4,w,45-3*i, h*(x+6),y+19,-4,w+3,43-3*i,body.base);
            BAND(h*(x+5),y+14,-4,w+4,45-3*i, h*(x+6),y+20,-4,w+5,44-3*i,
                 i==2?body.trim:body.shade);
        }
        int vanes=coat==2?0:(coat==1?1:3);
        for(int k=0;k<vanes;k++){
            float high=coat==3?39:coat==4?26:13;
            fold(s,A(65+k*12,95,18),A(85+k*12,115,-35),A(108+k*12,121,7),
                 A(115+k*15,84-high+k*14,-25),body.lit,body.trim);
        }
        BAND(h*111,177,0,25,25, h*132,254,31,16,18,bracer.base);
        BAND(h*111,181,0,28,29, h*114,196,7,30,31,bracer.trim);
        BAND(h*115,195,8,29,33, h*131,245,28,22,23,bracer.lit);
        fold(s,A(105,195,27),A(140,191,15),A(139,223,43),A(133,247,55),bracer.base,bracer.trim);
        BAND(h*130,244,29,23,25, h*132,258,32,20,20,bracer.shade);
        BAND(h*132,256,32,17,20, h*130,286,40,16,17,dark);
        for(int i=0;i<3;i++){
            float y=258+8*i;
            BAND(136*h,y,y-217,14,15,136*h,y+5,y-214,15,14,i?chain:bracer.base);
        }
        twin(s,h,o->part[WEAPON],drawn);
#undef A
    }
    /* High cowl, cheek guards and a separate crown for each helm family. */
    BAND(0,69,0,39,32, 0,96,0,57,47,body.trim);
    BAND(0,72,0,47,39, 0,81,0,52,42,body.shade);
    BAND(0,10,0,22,24, 0,39,0,42,43,head.base);
    BAND(0,35,0,38,48, 0,67,2,29,39,dark);
    BAND(0,48,4,33,40, 0,77,10,15,34,head.shade);
    BAND(0,2,-4,11,15, 0,25,0,37,41,head.lit);
    BAND(0,23,0,36,45, 0,36,0,44,52,head.base);
    for(int j=0;j<2;j++){
        float h=j?1:-1;
#define H(x,y,z) vertex(h*(x),y,z)
        fold(s,H(0,25,53),H(3,44,57),H(36,28,40),H(53,35,6),head.trim,head.lit);
        fold(s,H(0,45,49),H(11,42,54),H(29,37,43),H(9,48,52),GOLD,CREAM);
        fold(s,H(4,54,52),H(36,35,25),H(13,70,42),H(0,79,40),head.base,head.lit);
        fold(s,H(35,29,-22),H(28,36,35),H(52,63,17),H(39,86,-27),head.trim,head.base);
        if(helm==2){
            BAND(h*38,29,0,9,12, h*38,58,0,12,18,head.trim);
        }else{
            float reach=helm==1?74:helm==4?48:helm==5&&j?51:82;
            float tip=helm==1?-10:helm==5&&j?4:-53;
            fold(s,H(9,29,38),H(30,6,19),H(45,14,31),H(reach,tip,helm==4?-51:12),head.trim,head.lit);
            if(helm>=3)fold(s,H(23,17,-8),H(48,44,-6),H(39,32,-42),
                           H(69,helm==5?-22:9,-79),head.base,head.trim);
        }
#undef H
    }
#undef BAND
}
static int spin_preview(const Brush *b,const Preview *v){
    const BoxMenu *m=v->m;
    Stage s;
    float yaw=(m->turn-7.f)*.0436332313f,tilt=.036f+.01745329f*m->tilt;
    s.sn=sinf(yaw);s.cs=cosf(yaw);s.pitch=sinf(tilt);s.cp=cosf(tilt);
    s.count=0;
    suit_mesh(&s,&v->proposed.outfit,!m->sheathed);
    qsort(s.faces,s.count,sizeof(Face),by_depth);
    for(int i=0;i<s.count;i++){
        const Face *f=s.faces+i;
        tri(b,f->a.x,f->a.y,f->b.x,f->b.y,f->c.x,f->c.y,f->ink);
    }
    return s.count;
}
