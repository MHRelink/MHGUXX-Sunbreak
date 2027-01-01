#pragma once
typedef uint32_t Addr;
enum {
    SMITH_TICK=0x6f1ae8, SMITH_CURSOR=0x1f64, SMITH_LIST=0x2d14,
    PLAYER_MANAGER=0x1885b58, GAME_CONTROL=0x188ca48,
    STATUS_TICK=0x672b98, INFO_TICK=0x67443c, MAIN_MENU=0x177e424, HUNT_MENU=0x177aeb8,
    EQUIP_TICK=0x718084, LEFT_DRAW=0x5c1fa4, SET_TEXT=0x56ea08,
    SHOW_NODE=0x54533c, SOUND=0x54f260, DESCRIPTION=0x714e34,
    LABEL_TEXT=0x55bac0, SCREEN=0x55d2b4, GET_PANEL=0x65cb3c, HELP=0x6431bc,
    SLOT_MANAGER=0x188c76c, PAD_MANAGER=0x188c670, STRINGS=0x1899220, UI_ROOT=0x1838bd8
};
static Addr base,strings;
static uint32_t read_word(Addr addr){
    uint32_t x=0;
    if(addr)host->guest_read_u32(host,addr,&x);
    return x;
}
static uint8_t read_byte(Addr addr){
    uint8_t x=0;
    if(addr)host->guest_read_bytes(host,addr,&x,1);
    return x;
}
static uint32_t gu(unsigned offset,Addr a,Addr b,Addr c,Addr d){
    uint32_t args[]={a,b,c,d},x=0;
    if(host->guest_call(host,base+offset,args,4,&x))return 0;
    return x;
}
