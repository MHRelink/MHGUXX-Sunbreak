/* Browse actual GU items. Keep slot numbers on the game thread. Only the
 * eight labels and selected piece are needed by the display. No collection
 * is persisted and no native confirm is fabricated. */
#pragma once
enum { GU_BOX=0x1856fe8, GU_LIMIT=0x1418e0, GU_ROW=0x143894,
       GU_WORN=0x144590, GU_CAPACITY=2000, ROWS=8 };
typedef struct {
    Piece item;
    unsigned worn,valid;
} Candidate;
typedef struct {
    uint16_t slot[GU_CAPACITY];
    unsigned total,first,limit;
    Candidate page[ROWS];
} Vault;
static unsigned piece_kind(unsigned i){return i==WEAPON?SB_DB+7:i;}
static int box_scan(Vault *v,unsigned part){
    Addr box=read_word(base+GU_BOX);
    unsigned limit=box?gu(GU_LIMIT,box,0,0,0):0;
    if(part>=PARTS||!limit||limit>GU_CAPACITY||limit%100)return 0;
    if(gu(GU_ROW,box,0,0,0)!=box+28||gu(GU_ROW,box,0,limit-1,0)!=box+28+44*(limit-1))return 0;
    v->limit=limit;v->first=GU_CAPACITY;v->total=0;
    for(unsigned j=0;j<limit;j+=50){
        uint8_t rows[50][44];
        if(host->guest_read_bytes(host,box+28+44*j,rows,sizeof rows))return 0;
        for(unsigned i=0;i<50;i++)if((rows[i][4]&31)==piece_kind(part))
            v->slot[v->total++]=(uint16_t)(j+i);
    }
    return v->total&&box==read_word(base+GU_BOX);
}
static int box_row(Piece *out,unsigned slot,unsigned part){
    Addr box=read_word(base+GU_BOX),tables=read_word(base+EQUIPMENT_TABLE);
    Addr row=box&&slot<GU_CAPACITY?gu(GU_ROW,box,0,slot,0):0;
    if(!tables||!row||row!=box+28+44*slot||part>=PARTS||
       (half(row+4)&31)!=piece_kind(part))return 0;
    *out=(Piece){0};
    return read_piece(out,part,row,tables);
}
static void box_page(Vault *v,unsigned part,unsigned cursor){
    unsigned first=cursor/ROWS*ROWS;
    if(v->first==first)return;
    v->first=first;
    memset(v->page,0,sizeof v->page);
    Addr box=read_word(base+GU_BOX);
    for(unsigned j=0;j<ROWS&&first+j<v->total;j++){
        Candidate *c=v->page+j;
        unsigned slot=v->slot[first+j];
        c->valid=box&&box_row(&c->item,slot,part);
        if(c->valid)c->worn=!!gu(GU_WORN,box,slot,0,0);
    }
}
/* GU has initialized a 10 x 10 grid. Move only its transient cursor on the
 * accepted input. The following GU tick updates its own comparison and help.
 * With a foreign UI, sort change or missing item we leave the cursor alone. */
static int position_native(Addr ui,unsigned slot,unsigned limit,unsigned part,const Piece *expected){
    if(!ui||slot>=limit||!limit||limit>GU_CAPACITY||limit%100||
       read_word(ui+0x40)!=3||read_word(ui+0x74)!=5||read_word(ui+0x58)!=2||
       read_word(ui+0x84)||read_word(ui+0x88)||read_word(ui+0x338)||
       read_word(ui+0x188)!=0x0a0a0000||half(ui+0x18c)||half(ui+0x18e)!=limit/100||
       half(ui+0x190)!=limit)return 0;
    Piece live={0};
    if(!box_row(&live,slot,part)||memcmp(&live,expected,sizeof live))return 0;
    const uint8_t target[6]={(uint8_t)(slot%10),(uint8_t)(slot/10%10),10,10,(uint8_t)(slot/100),0};
    return !host->guest_write_bytes(host,ui+0x188,target,sizeof target);
}
