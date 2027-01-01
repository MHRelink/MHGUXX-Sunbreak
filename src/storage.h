/* The original save directory is read only for optional SB01 import. New
 * records live in this module's data folder. The game never indexes them. */
#pragma once
typedef struct {
    char magic[4];
    uint32_t serial, slot, preset;
    uint8_t style, source, level[SB_LEVELS];
    uint32_t check;
} Legacy;
_Static_assert(sizeof(Legacy)==32, "SB01 on-disk layout");

static uint32_t checksum(const void *data,size_t n){
    const uint8_t *bytes=data;
    uint32_t hash=2166136261u;
    for(size_t i=0;i<n;i++)hash=(hash^bytes[i])*16777619u;
    return hash;
}
#define DIGEST(value) checksum(&(value),sizeof(value)-sizeof(uint32_t))
static void box_path(char *out,unsigned slot,unsigned side){
    snprintf(out,48,"box_%u_%c.bin",slot,side?'b':'a');
}
static Profile initial(unsigned slot){
    return (Profile){.magic={'S','B','0','2'},.slot=slot};
}
static void import_legacy(Hunter *h,Profile *p){
    unsigned serial=0;
    for(unsigned i=0;i<2;i++){
        char file[48];
        snprintf(file,sizeof file,"save_0/sunbreak_%u_%c.bin",p->slot,i?'b':'a');
        if(!host->save_exists(host,file))continue;
        int n=0;
        void *data=NULL;
        if(host->save_read(host,file,&data,&n,4096)||!data){h->readonly=1;continue;}
        Legacy old={0};
        if(n==sizeof old)memcpy(&old,data,sizeof old);
        host->asset_free(data);
        if(n<(int)sizeof old){h->recovered=1;continue;}
        if(n!=sizeof old||memcmp(old.magic,"SB01",4)||old.slot!=p->slot){
            h->readonly=1;continue;
        }
        if(!old.serial||((old.serial-1)&1)!=i||old.check!=DIGEST(old)||old.preset>3||
           old.style>1||old.source>1||!sb_levels_valid(old.level)){
            h->recovered=1;continue;
        }
        if(old.serial<=serial)continue;
        serial=old.serial;
        p->style=!old.preset?PERSONAL:old.preset==1||(old.preset==3&&!old.style)?CLASSIC:SUNBREAK;
        p->trial_levels=old.preset==2||(old.preset==3&&old.style&&old.source);
        memcpy(p->manual,old.level,SB_LEVELS);
    }
    h->imported=serial;
}
static void load(Hunter *h,unsigned slot){
    Profile p=initial(slot);
    unsigned exists=0;
    for(unsigned i=0;i<2;i++){
        char path[48];box_path(path,slot,i);
        if(!host->data_exists(host,path))continue;
        exists=1;
        void *data=NULL;
        int n=0;
        if(host->data_read(host,path,&data,&n,4096)||!data){h->readonly=1;continue;}
        Profile f={0};
        if(n==sizeof f)memcpy(&f,data,sizeof f);
        int foreign=n>=4&&memcmp(data,"SB02",4);
        host->asset_free(data);
        if(foreign||n>(int)sizeof f){h->readonly=1;continue;}
        if(n!=(int)sizeof f){h->recovered=1;continue;}
        if(f.slot!=slot){h->readonly=1;continue;}
        if(!f.serial||((f.serial-1)&1)!=i||f.check!=DIGEST(f)){
            h->recovered=1;continue;
        }
        /* A recognized file with unfamiliar content may belong to a newer
         * catalog. Preserve both sides instead of discarding unknown gear. */
        if(!valid(&f)){h->readonly=1;continue;}
        if(f.serial>p.serial)p=f;
    }
    if(!exists)import_legacy(h,&p);
    if(exists&&!p.serial)h->readonly=1;
    h->profile=h->readonly?initial(slot):p;
    h->loaded=1;
    log_line("slot=%u revision=%u gear=%u style=%u imported=%u readonly=%u recovered=%u",
             slot,h->profile.serial,h->profile.gear,h->profile.style,h->imported,h->readonly,h->recovered);
}
static int editable(const Hunter *h){
    return h&&h==current&&h->loaded&&!h->readonly&&!h->in_quest;
}
static int apply(Hunter *h,Profile next){
    if(!editable(h)||next.slot!=h->profile.slot||next.serial!=h->profile.serial||
       next.serial==UINT32_MAX||memcmp(next.magic,"SB02",4)||!valid(&next))return 0;
    char path[48];box_path(path,next.slot,next.serial&1);
    next.serial++;
    next.check=DIGEST(next);
    if(!h->sandbox&&host->data_write(host,path,&next,sizeof next))return 0;
    h->profile=next;
    log_line("%s slot=%u revision=%u gear=%u style=%u kit=%u tickets=%u",
             h->sandbox?"trial":"saved",next.slot,next.serial,next.gear,next.style,
             next.granted,next.tickets);
    return 1;
}
#if SB_TEST_UNLOCK
static int toggle_trial(Hunter *h){
    if(!editable(h))return 0;
    if(h->sandbox){
        h->profile=h->before_trial;
        h->sandbox=0;
        log_line("trial discarded slot=%u",h->profile.slot);
        return 1;
    }
    h->before_trial=h->profile;
    h->sandbox=1;
    Profile next=h->profile;
    starter(&next);
    for(unsigned i=1;i<CAPACITY;i++)next.stock[i]=(uint8_t)limit(i);
    if(apply(h,next))return 1;
    h->sandbox=0;
    return 0;
}
#endif
