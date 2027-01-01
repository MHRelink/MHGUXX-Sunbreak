/* Original silhouettes on a fifteen-unit grid. Each span is emitted as one
 * rectangle. Mirrors, tints and strokes share the same RM draw callback. */
#pragma once
static const char *const symbols[][15]={
    [WEAPON]={
        "#             #", "o#           #o", "o+#         #+o",
        "o++#       #++o", " o++#     #++o ", "  o++#   #++o  ",
        "   o++# #++o   ", "    o++#++o    ", "   # o++#o #   ",
        "   +#o#++##+   ", "    o# o+#o    ", "   ##o   o##   ",
        "  ##  + +  ##  ", " +#         #+ ", "##           ##"},
    [HEAD]={
        "       #       ", " #    #+#    # ", " ##  +#o#+  ## ",
        " o##++#o#++##o ", "  o+##o#o##+o  ", "  +oo+### +o+  ",
        " ##+ooooooo+## ", "  +##+o#o+##+  ", "  +o   #   o+  ",
        "  #+   +   +#  ", " #++o  +  o++# ", " #+oo+   +oo+# ",
        " ++ o++o++o ++ ", " +   +###+   + ", "      ooo      "},
    [CHEST]={
        "   ##     ##   ", "  #++o   o++#  ", " #++#o   o#++# ",
        "##+++##o##+++##", "+ooo+o#+#o+ooo+", " #++#++#++#++# ",
        "   ##++o++##   ", "   ++#o#o#++   ", "   oo+### +o   ",
        "    ++o#o++    ", "   #oo+++oo#   ", "   ##+ooo+##   ",
        "   o++###+ +   ", "    ooooooo    ", "               "},
    [ARMS]={
        "    #########  ", "   ##+++++++o  ", "    oo+++ooo   ",
        "   #++++++++o  ", "    oooooooo   ", "    +######+   ",
        "   ++++oooo+   ", " # o#####++o   ", " #++oo+++oo#   ",
        " #+++######o   ", "  +++++++++o   ", "  o+o+o+o+o    ",
        "  o+o+o+o+o    ", "   + + + +     ", "               "},
    [WAIST]={
        "               ", "  ###########  ", "  +++o###o+++  ",
        "  oooo#+#oooo  ", "  ####ooo####  ", "  +o+o###o+o+  ",
        " #+o+o+++o+o+# ", " #+o#o+++o#o+# ", " #+o#o+# +#o+# ",
        " ++o+o+++o+o++ ", "#o +o+oo o+o+ #", "## ++o+++o++ ##",
        " o +#+o+o+#+ o ", "   o+  +  +o   ", "               "},
    [LEGS]={
        "   #### ####   ", "   o+++ +++o   ", "   +o++ ++o+   ",
        "   ++o+ +o++   ", "  ####o o####  ", "  #++#o o#++#  ",
        "  o+++o o+++o  ", "   #++o o++#   ", "   #o+o o+o#   ",
        "  +#++o o++#+  ", "  +++o  o++++  ", " ##++o   o++## ",
        "##+++o   o+++##", "oooooo   oooooo", "               "},
    [CHARM]={
        "     #####     ", "   ##     ##   ", "  #         #  ",
        " #           # ", " #           # ", "  +         +  ",
        "   ++ +#+ ++   ", "     #+++ #    ", "    #+ooo+#    ",
        "   #+o+#+o+#   ", "   +o+###+o+   ", "    +o+#+o+    ",
        "     ++o++     ", "      +++      ", "       +       "},
    [JEWEL]={
        "               ", "    #######    ", "   #++###++#   ",
        "  #++#+++#++#  ", " #++#+++++#++# ", "###############",
        " o++#+++++#++o ", "  o++#+++#++o  ", "   o+#+++# +   ",
        "    o+# #+o    ", "     o#+#o     ", "      o#o      ",
        "       +       ", "               ", "               "}
};
static Ink hue(unsigned key){
    if(!known(key))return DIM;
    static const Ink dye[]={0x96cafdffu,0xd487ffffu,0xffab51ffu,0xff746fffU,0x85d4f9ffu,0xff78abffu};
    const Item *item=catalog+key;
    if(rarity(key))return rarity(key)==8?0x8cdaeeffu:0xff9930ffu;
    if(item->kind>=JEWEL){
        unsigned id=item->skill[0].id;
        return id==1||id==120?CORAL:id==6||id==104?JADE:id==131||id==137?dye[1]:GOLD;
    }
    return dye[item->family?item->family:(key-1)%5+1];
}
static void symbol(const Brush *b,unsigned kind,float x,float y,float width,Ink ink){
    if(kind>=RAMPAGE)kind=JEWEL;
    float size=width/15;
    float ox=x-width/2,oy=y-width/2;
    Ink shade=((ink&0xfefefe00u)>>1)|0xffu;
    Ink light=shade+0x75757500u;
    for(int j=0;j<15;j++){
        const char *line=symbols[kind][j];
        for(int i=0;i<15;){
            int a=i++;
            while(i<15&&line[i]==line[a])i++;
            if(line[a]==' ')continue;
            Ink col=line[a]=='o'?shade:line[a]=='#'?light:ink;
            fill(b,ox+size*a,oy+size*j,size*(i-a)+.35f,size+.4f,col);
        }
    }
}
static void icon(const Brush *b,float x,float y,float width,unsigned key){
    if(known(key))symbol(b,catalog[key].kind,x,y,width,hue(key));
}
static void socket_icon(const Brush *b,float x,float y,unsigned rank,unsigned key,int rampage){
    Ink color=key?hue(key):0x5c5d61ffu;
    Ink rim=rampage?CORAL:0xd6d6d0ffu;
    if(!rank){fill(b,x-6,y-1,12,3,0x6c6962ffu);return;}
    bevel(b,x-16,y-15,32,27,8,rim);bevel(b,x-13,y-13,26,22,6,DARK);
    lozenge(b,x,y-3,10,9,color);
    if(key)tri(b,x-9,y-3,x,y-11,x-2,y-3,CREAM);
    for(unsigned j=0;j<rank;j++){
        float dx=x+7.5f*(j-(rank-1)*.5f);
        tri(b,dx-3.6f,y+15,dx,y+8,dx+3.6f,y+15,rim);
    }
}
/* A hanging fabric banner belongs to the facility, not to each subpage.
 * The main-menu reader deliberately has no facility banner. */
static void cloth(const Brush *b,float x,float w){
    fill(b,x+3,37,w,90,0x020309aau);
    for(int i=0;i<8;i++)
        fill(b,x,32+11*i,w,12,0x202d4bffu-0x02020300u*i);
    fill(b,x,34,2,86,0x485672ffu);
    fill(b,x+3,37,w-7,2,0x525c744au);
    braid(b,x+5,86,w-10,42,24,0x3c48666fu);
    fill(b,x+2,114,w-4,2,0x30374cffu);
    for(float a=x+4;a<=x+w-9;a+=w>110?103:67){
        fill(b,a-1,20,13,18,0x101321ddU);
        fill(b,a,20,11,22,0x1c2844ffu);
        fill(b,a,21,2,19,0x647692ffu);
        fill(b,a+2,21,8,2,0x444e6bffu);
    }
}
static void signboard(const Brush *b,const char *label,unsigned smith){
    fill(b,0,21,602,13,0x18110dffu);
    fill(b,0,22,599,8,0x7f6a4fffU);fill(b,0,22,599,2,0xe1cda0ffu);
    cloth(b,26,84);cloth(b,118,423);
    if(smith){
        fill(b,49,70,38,7,CREAM);fill(b,55,77,25,8,CREAM);
        fill(b,60,85,16,7,CREAM);fill(b,52,92,31,4,CREAM);
        tri(b,87,70,98,70,86,78,CREAM);
        tri(b,43,53,59,57,48,68,CREAM);
        tri(b,58,58,78,67,77,63,CREAM);
    }else{
        fill(b,43,55,50,13,CREAM);fill(b,44,72,48,20,CREAM);
        for(int i=0;i<2;i++){
            fill(b,49+33*i,55,5,37,0x1b2135ffu);
            fill(b,60,73+11*i,16,4,0x1b2135ffu);
        }
        lozenge(b,68,69,7,7,0x1b2135ffu);lozenge(b,68,70,4,4,GOLD);
    }
    word(b,330,78,393,34,CREAM,1,label);
}
static void ribbon(const Brush *b,float x,float y,float w,const char *label,int chosen){
    if(chosen)x+=10;
    bevel(b,x-2,y-2,w+4,50,24,0x000000ffu);
    bevel(b,x,y,w,46,23,chosen?0xb59557ffu:0x454546ffu);
    bevel(b,x+3,y+3,w-6,40,20,chosen?0x634b30ffu:0x040405ffu);
    if(chosen)braid(b,x+22,y+12,w-40,45,22,0x39251367u);
    word(b,x+62,y+22,w-89,25,CREAM,0,label);
}
static void gem_mark(const Brush *b,float x,float y,unsigned id){
    Ink hue=id==1||id==120||id==131?0xeb675dffu:id==6||id==145||id==117?0xbe80f0ffu:
            id==104||id==138?0x65d8daffu:id==57||id==88?0x8ad482ffu:0xe8ad67ffu;
    bevel(b,x-15,y-15,30,30,7,hue);bevel(b,x-12,y-12,24,24,6,0x16181bffu);
    lozenge(b,x,y,9,11,hue);lozenge(b,x,y,4,6,DARK);disc(b,x,y,2,CREAM);
}
