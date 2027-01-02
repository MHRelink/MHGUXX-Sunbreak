#pragma once
/* RM shared keys survive process exit. Clear stale state on startup and
 * release on every exit path. No writes to the hunter or the save file. */
#define SB_OWNER_KEY "sunbreak.db.owner.v1"
static unsigned owner_published;
static void reset_owner(void){
    owner_published=0;
    if(host&&host->shared_exists&&host->shared_delete&&host->shared_exists(host,SB_OWNER_KEY)>0){
        if(host->shared_delete(host,SB_OWNER_KEY))log_line("cannot clear stale skill owner");
    }
}
static void publish_owner(unsigned active){
    if(active==owner_published)return;
    if(active){
        if(!host->mod_loaded||!host->mod_loaded(host,"gu-levels"))return;
        const char *v=host->mod_version?host->mod_version(host,"gu-levels"):NULL;
        if(!v||strcmp(v,"1.0.0"))return;
        if(!host->shared_set||!host->shared_delete||host->shared_set(host,SB_OWNER_KEY,"1",1)){
            log_line("skill isolation unavailable");
            if(host->notify)host->notify(host,"Sunbreak","秘传珠隔离失败 / Jewel isolation unavailable");
            return;
        }
    }else if(host->shared_delete(host,SB_OWNER_KEY)){
        log_line("skill owner release failed");
        return;
    }
    owner_published=active;
    log_line("skill owner sunbreak=%u",active);
}
