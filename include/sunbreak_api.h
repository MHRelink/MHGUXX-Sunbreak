/* Sunbreak rules v1. Copy this declaration into consumers at build time.
 * No link-time dependency. Tables are borrowed for one game-thread call. */
#pragma once
#include <stdint.h>
#include "mod_native_resources.h"

#define SB_MOD "sunbreak-core"
#define SB_RULES "sunbreak.rules"
#define SB_ABI 1u
enum { SB_LOCAL, SB_GU, SB_STYLE, SB_LOADOUT };
enum { SB_TOWN, SB_DEPART, SB_REPORT };
enum { SB_LOCAL_ON=1, SB_EQUIPPED=2, SB_GUILD=4, SB_OWNS=8, SB_ENABLED=16 };
enum { SB_DB=11, SB_DB_MASK=0x3ff };
enum { SB_HELLION, SB_PROLONG, SB_BURST, SB_ADRENALINE, SB_BLADESCALE,
       SB_WIND, SB_BERSERK, SB_STRIFE, SB_WHISPERER, SB_REDIRECTION, SB_LEVELS };

typedef struct {
    uint32_t size, slot, weapon, phase, flags, supported;
    const char *module; /* valid for this synchronous call only */
} SbRequest;
typedef struct {
    uint32_t size, slot, weapon, revision, departure, mode, valid;
    uint8_t level[SB_LEVELS];
} SbSnapshot;
typedef struct {
    RmInterfaceHeader header;
    int (*resolve)(const SbRequest *in, SbSnapshot *out);
} SbRules;
static inline int sb_levels_valid(const uint8_t *v){
    for (unsigned i=0;i<SB_LEVELS;i++) if(v[i]>3) return 0;
    return v[SB_HELLION]<=1 && v[SB_BERSERK]<=2 &&
           (v[SB_REDIRECTION]==0 || v[SB_REDIRECTION]==2);
}
