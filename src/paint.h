/* Drawing vocabulary for the armory. Units are proportional to a 1920x1080
 * screen. Only the current RM frame owns a draw list. All marks are drawn
 * here. The OFL menu font is bundled in the module. */
#pragma once
typedef uint32_t Ink;
#define CREAM  0xf9f9f9ffu
#define GOLD   0xf4d48bffu
#define BRASS  0xb8995effu
#define DIM    0xc6bdaaffu
#define RULE   0x8c764f9fu
#define DARK   0x0c1019ffu
#define JADE   0x5cfd73ffu
#define CORAL  0xff5743ffu
#define ACTIVE 0xffe988ffu
#define BLUE   0x94d8ffffu
#define PAPER  0x211d1cffu
typedef struct {
    const RmHudFrame *f;
    float x,y,k;
    unsigned zh;
} Brush;
#define TR(z,e) (b->zh?(z):(e))
static void fill(const Brush *b,float x,float y,float w,float h,Ink color){
    if(w<=0||h<=0)return;
    float x1=b->x+x*b->k,y1=b->y+y*b->k;
    b->f->rect(x1,y1,x1+w*b->k,y1+h*b->k,color,0);
}
static void disc(const Brush *b,float x,float y,float r,Ink color){
    b->f->circle(b->x+x*b->k,b->y+y*b->k,r*b->k,color);
}
static void tri(const Brush *b,float x,float y,float x1,float y1,float x2,float y2,Ink color){
    if((x1-x)*(y2-y)<(x2-x)*(y1-y)){
        float t=x1;x1=x2;x2=t;t=y1;y1=y2;y2=t;
    }
    b->f->triangle(b->x+x*b->k,b->y+y*b->k,b->x+x1*b->k,b->y+y1*b->k,
                   b->x+x2*b->k,b->y+y2*b->k,color);
}
static void lozenge(const Brush *b,float x,float y,float w,float h,Ink color){
    tri(b,x-w,y,x,y-h,x,y+h,color);tri(b,x,y-h,x+w,y,x,y+h,color);
}
static void edge(const Brush *b,float x,float y,float w,float h,float d,Ink color){
    fill(b,x,y,w,d,color);fill(b,x,y+h-d,w,d,color);
    fill(b,x,y+d,d,h-d-d,color);fill(b,x+w-d,y+d,d,h-d-d,color);
}
static void bevel(const Brush *b,float x,float y,float w,float h,float d,Ink color){
    fill(b,x+d,y,w-2*d,h,color);
    fill(b,x,y+d,d,h-2*d,color);fill(b,x+w-d,y+d,d,h-2*d,color);
    tri(b,x,y+d,x+d,y+d,x+d,y,color);
    tri(b,x,y+h-d,x+d,y+h-d,x+d,y+h,color);
    tri(b,x+w,y+d,x+w-d,y+d,x+w-d,y,color);
    tri(b,x+w,y+h-d,x+w-d,y+h-d,x+w-d,y+h,color);
}
/* Horizontal alignment: 0 left, 1 center, 2 right. y is always the center. */
static void word(const Brush *b,float x,float y,float w,float size,Ink color,int align,const char *s){
    if(!s||!*s||w<=0)return;
    float tw=0,th=0,px=size*b->k*(b->k<.58f?1.44f:1.37f);
    b->f->measure(px,s,&tw,&th);
    if(tw>w*b->k){
        px*=w*b->k/tw;
        b->f->measure(px,s,&tw,&th);
    }
    float xx=b->x+x*b->k-align*tw*.5f,yy=b->y+y*b->k-th*.5f;
    float shadow=1.6f*b->k;
    b->f->text(xx-shadow,yy-shadow,px,0x000000ddu,s);
    b->f->text(xx+shadow,yy+shadow,px,0x000000ffu,s);
    b->f->text(xx,yy,px,color,s);
}
static void number(const Brush *b,float x,float y,float w,float size,Ink color,int align,const char *fmt,...){
    char tmp[192];
    va_list ap;va_start(ap,fmt);vsnprintf(tmp,sizeof tmp,fmt,ap);va_end(ap);
    word(b,x,y,w,size,color,align,tmp);
}
/* Independently drawn common window and cloth patterns. Only the border is
 * opaque, so changes of scene and camera angle remain visible through it. */
static void crest(const Brush *b,float x,float y,float w,float h,Ink color){
    tri(b,x-w,y+h,x,y,x-w*.35f,y+h,color);
    tri(b,x+w,y+h,x,y,x+w*.35f,y+h,color);
}
static void braid(const Brush *b,float x,float y,float w,float pitch,float h,Ink color){
    for(float u=x+pitch*.5f;u<x+w-pitch*.45f;u+=pitch){
        crest(b,u,y,pitch*.49f,h,color);
        lozenge(b,u,y+h*.78f,pitch*.075f,h*.17f,color);
    }
}
static void border(const Brush *b,float x,float y,float w,float h,Ink color,float d){
    float a=13;
    for(int i=0;i<2;i++){
        fill(b,x+a,y+(i?h-d:0),w-a*2,d,color);
        fill(b,x+(i?w-d:0),y+a,d,h-a*2,color);
    }
    for(unsigned j=0;j<4;j++){
        float cx=x+(j&1?w:0),cy=y+(j&2?h:0);
        float u=j&1?-1:1,v=j&2?-1:1;
        fill(b,cx+u*a-d*.5f,cy+v*a*.5f-a*.5f,d,a+d*.5f,color);
        fill(b,cx+u*a*.5f-a*.5f,cy+v*a-d*.5f,a+d*.5f,d,color);
        edge(b,cx+u*3-(u<0?14:0),cy+v*3-(v<0?14:0),14,14,d,color);
    }
}
static void window_frame(const Brush *b,float x,float y,float w,float h,int focus){
    x+=5;y+=5;w-=10;h-=10;
    fill(b,x+3,y+12,w-6,h-24,0x000000c9u);
    fill(b,x+12,y+3,w-24,9,0x000000c9u);
    fill(b,x+12,y+h-12,w-24,9,0x000000c9u);
    border(b,x-2,y-2,w+4,h+4,0x050403ffu,7);
    border(b,x+1,y+1,w-2,h-2,focus?0x967d43ffu:0x756534ffu,2.5f);
}
static void plaque(const Brush *b,float x,float y,float w,const char *text){
    y+=4;
    bevel(b,x-2,y-2,w+4,41,20,0x050302ffu);
    bevel(b,x,y,w,37,18,0x806d3affu);
    bevel(b,x+2,y+2,w-4,33,16,0x020407ffu);
    bevel(b,x+7,y+5,w-14,27,13,0x152f47ffu);
    for(int i=0;i<2;i++){
        float xx=x+(i?w:0),dir=i?-1.f:1.f;
        lozenge(b,xx+dir*13,y+18,14,14,0x776632ffu);
        lozenge(b,xx+dir*13,y+18,11,11,0x050302ffu);
        for(unsigned j=0;j<7;j++){
            float a=xx+dir*(33+9*j);
            tri(b,a,y+6,a+dir*7,y+18,a,y+31,0x7cacd01bu);
        }
    }
    word(b,x+w*.5f,y+17,w-64,25,CREAM,1,text);
}
static void line_rule(const Brush *b,float x,float y,float w){
    for(float at=x;at+5<x+w;at+=13)fill(b,at,y,7,2,0x66666688u);
}
static void band(const Brush *b,float x,float y,float w,float h,Ink color){
    /* The central field is constant. Both ends fade over 10% of its width. */
    fill(b,x+w*.1f,y,w*.8f,h,color);
    for(int i=0;i<6;i++){
        Ink toned=(color&0xffffff00u)|((color&255)*(i+1)/7);
        float offset=w*i/60;
        fill(b,x+offset,y,w/60+.4f,h,toned);
        fill(b,x+w-offset-w/60,y,w/60+.4f,h,toned);
    }
}
static void row(const Brush *b,float x,float y,float w,float h,int hot){
    Ink shade=hot?0x856b4cfaU:0x1e1d1ff5U;
    band(b,x,y,w,h,shade);
    if(hot){
        band(b,x,y,w,2,0xefd49effu);
        band(b,x,y+h-2,w,2,0xc4a06dffu);
    }
    for(float u=x+30;u<x+w-15;u+=33){
        Ink motif=hot?0x36211277u:0x59595958u;
        crest(b,u,y+h-13,10,10,motif);
        crest(b,u,y+13,10,-10,motif);
        lozenge(b,u+16,y+8,2,2,motif);
        lozenge(b,u+16,y+h-8,2,2,motif);
    }
}
static void selected(const Brush *b,float x,float y,float w,float h){
    row(b,x,y,w,h,1);
}
static void tile(const Brush *b,float x,float y,float w,float h,int hot){
    fill(b,x,y,w,h,0x070707ffu);
    fill(b,x+3,y+3,w-6,h-6,hot?0x594523ffu:0x202023ffu);
    lozenge(b,x+w/2,y+h/2,w*.41f,h*.41f,hot?0x846234ffu:0x303035ffu);
    lozenge(b,x+w/2,y+h/2,w*.31f,h*.31f,hot?0x524129ffu:0x222223ffu);
    edge(b,x,y,w,h,hot?3:1.5f,hot?0xcda344ffu:0x050508ffu);
}
static void badge(const Brush *b,float x,float y,const char *key){
    float w=key[1]?46:32;
    if(!key[1]&&key[0]!='R'&&key[0]!='L'){
        disc(b,x,y,16.5f,0x030303ffu);disc(b,x,y,14.5f,CREAM);
    }else{
        bevel(b,x-w/2-2,y-16,w+4,32,5,0x020202ffu);
        bevel(b,x-w/2,y-14,w,28,4,CREAM);
    }
    float tw,th,px=25*b->k;
    b->f->measure(px,key,&tw,&th);
    b->f->text(b->x+x*b->k-tw/2,b->y+y*b->k-th/2,px,DARK,key);
}
static void levels(const Brush *b,float x,float y,unsigned level,unsigned max){
    for(unsigned i=0;i<max;i++){
        float at=x+i*24;
        Ink col=i<level?0x62b4f2ffu:0x303034ffu;
        tri(b,at,y+15,at+8,y,at+28,y,col);
        tri(b,at,y+15,at+28,y,at+20,y+15,col);
        if(i<level)fill(b,at+9,y+1,16,2,0xb2defaffu);
    }
}
/* Wrap UTF-8 at a space or a character boundary before fitting the last
 * line. Limits count Unicode code points, never bytes of a CJK character. */
static void lines(const Brush *b,float x,float y,float width,float size,float pitch,
                  Ink ink,unsigned max_lines,const char *s){
    if(!s)return;
    while(*s&&max_lines){
        unsigned units=0;
        const char *end=s,*space=NULL;
        while(*end&&*end!='\n'){
            unsigned char octet=(unsigned char)*end;
            unsigned n=octet<128?1:octet<224?2:octet<240?3:4;
            unsigned d=octet<128?6:11;
            int close=!strncmp(end,"。",3)||!strncmp(end,"，",3)||!strncmp(end,"、",3)||
                      !strncmp(end,"）",3)||!strncmp(end,"】",3)||strchr(".,!?)",octet)!=NULL;
            if(end!=s&&!close&&max_lines>1&&units*size>=width*9.7f){
                if(space&&space>s&&octet<128)end=space;
                break;
            }
            units+=d;
            if(*end==' ')space=end;
            do{end++;}while(--n&&*end&&((unsigned char)*end&192)==128);
        }
        char line[256];
        size_t len=(size_t)(end-s);
        if(len>=sizeof line)return;
        memcpy(line,s,len);line[len]=0;
        word(b,x,y,width,size,ink,0,line);
        s=end;
        if(*s=='\n')s++;
        while(*s==' ')s++;
        max_lines--;y+=pitch;
    }
}
static void tab_pair(const Brush *b,float x,float y,float w,const char *left,const char *right,int index){
    badge(b,x-36,y+25,"L");badge(b,x+w+36,y+25,"R");
    for(unsigned j=0;j<2;j++){
        float a=x+w*j/2;
        int hot=j==(unsigned)index;
        bevel(b,a-2,y-2,w/2+4,53,6,0x070603ffu);
        bevel(b,a,y,w/2,49,6,hot?0xad955cffu:0x5b4b32ffu);
        for(int i=0;i<10;i++)fill(b,a+3,y+4+4*i,w/2-6,5,(hot?0x534122ffu:0x211906ffu)+0x02020200u*i);
        word(b,a+w/4,y+23,w/2-17,24,hot?CREAM:DIM,1,j?right:left);
    }
}
