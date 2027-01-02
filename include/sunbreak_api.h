/* Sunbreak rules v1. Copy this declaration into consumers at build time.
 * No link-time dependency. Tables are borrowed for one game-thread call. */
#pragma once
#include <stdint.h>
#include "mod_native_resources.h"

#define SB_MOD "sunbreak-core"
/* Optional monster -> local hunter, game thread only. Cache token on
 * infliction, never across hunts or faints. Zero ticks cures the status.
 * apply delegates drain only (original ABI). inflict delegates both drain
 * and the ailment. Check header.size for the tail and never use both. */
#define SB_BLIGHT "sunbreak.bloodblight"
enum { SB_BLIGHT_POLL=13, SB_BLIGHT_CONTACT=14, SB_BLIGHT_RELIEF=15 };
/* Plain phase 13 returns only loss. Opt-in detail adds remaining full
 * ailment ticks (bits 16..26), Silver Slicers (27) and challenge (28).
 * Phase 14 accepts the roster actor of a confirmed damaging contact.
 * Phase 15 is a level-three Heaven-Sent swap, returning remaining
 * ticks. Neither 14 nor 15 consumes the independent hit poll. */
enum { SB_BLIGHT_DETAIL=2, SB_SILVER_SLICERS=1u<<27, SB_LUNA_CHALLENGE=1u<<28 };
typedef struct {
    RmInterfaceHeader header;
    uint32_t (*token)(uint32_t actor);
    int (*apply)(uint32_t actor,uint32_t token,uint32_t ticks);
    int (*inflict)(uint32_t actor,uint32_t token,uint32_t ticks);
} SbBloodblight;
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
/* Optional tails for a weapon that publishes its switch skill catalog.
 * [scroll][row], 0-based. Chinese/English UTF-8 pairs. The borrowed strings
 * live for this call only. A null name ends a row. V1 base sizes never change. */
enum { SB_SCROLLS_TAG=0x53424131, SB_ACTIONS=5, SB_OPTIONS=3, SB_LABEL_BYTES=48, SB_HELP_BYTES=168 };
typedef struct {const char *name[2],*help[2];} SbAction;
typedef struct {
    SbRequest request;
    uint32_t tag, active;
    const SbAction (*catalog)[SB_OPTIONS];
    uint8_t local[2][SB_ACTIONS];
} SbScrollRequest;
typedef struct {
    uint32_t size, slot, weapon, revision, departure, mode, valid;
    uint8_t level[SB_LEVELS];
} SbSnapshot;
/* Returned only on DEPART when the core has an explicit choice. Otherwise
 * use both local scrolls. Check size and tag before reading the extension. */
typedef struct {
    SbSnapshot rules;
    uint32_t tag;
    uint8_t choice[2][SB_ACTIONS];
} SbScrollSnapshot;
/* Optional DEPART tail. Old clients receive their original prefix. */
enum { SB_STATUS_TAG=0x53425331 };
typedef struct {
    SbScrollSnapshot scroll;
    uint32_t status_tag,foray,trigger;
} SbStatusSnapshot;
/* Optional scroll-dependent skills. No actor pointers cross the ABI. */
enum { SB_SWAP_TAG=0x53425731 };
typedef struct {
    SbStatusSnapshot status;
    uint32_t swap_tag,mail,dereliction;
} SbSwapSnapshot;

/* Pull once per local update. Values are copied, never borrowed. */
enum { SB_VITAL_TAG=0x53425631, SB_VITAL_POLL=7 };
typedef struct {
    SbSwapSnapshot swap;
    uint32_t vital_tag,up,speed,kushala,rite,lust;
} SbVitalSnapshot;
enum { SB_CLEANSE=1 };
typedef struct {
    SbSnapshot rules;
    uint32_t pulse; /* upper 16 motion, lower 16 broken-part HP loss */
} SbVitalPulse;
enum { SB_MANTLE_TAG=0x53424d31, SB_MANTLE_POLL=9, SB_HEAVEN_ACTIVE=1 };
typedef struct {
    SbVitalSnapshot vital;
    uint32_t mantle_tag,powder,heaven,extra_wire,attack;
} SbMantleSnapshot;
/* Keep the v1 redirection byte restricted to 0/2 for older clients. */
enum { SB_CONDITION_TAG=0x53424332 };
typedef struct {
    SbMantleSnapshot mantle;
    uint32_t condition_tag,latent,redirect;
} SbConditionSnapshot;
/* Signed, unconverted loadout values. Never derive attack from a GU buff. */
enum { SB_DRAGON_TAG=0x53424431 };
typedef struct {
    SbConditionSnapshot condition;
    uint32_t dragon_tag,conversion,furious,heart;
    int32_t resist[5];
} SbDragonSnapshot;
/* Optional departure-only extension. Earlier clients keep the same prefix. */
enum { SB_BLOOD_TAG=0x53424231 };
typedef struct {
    SbDragonSnapshot dragon;
    uint32_t blood_tag,awakening;
} SbBloodSnapshot;
/* Optional departure tail. Never change the size reported to older clients. */
enum { SB_SURVIVAL_TAG=0x53425332 };
typedef struct {
    SbBloodSnapshot blood;
    uint32_t survival_tag,guts;
} SbSurvivalSnapshot;
/* Multiply only the weapon component. Entry 0 is attack in hundredths.
 * Entries 1..5 use Sunbreak element IDs, low 24 bits in ten-thousandths,
 * high byte = fixed element attack. Zero keeps the legacy hand path. */
enum { SB_BASES_TAG=0x53424232 };
typedef struct {
    SbSurvivalSnapshot survival;
    uint32_t bases_tag,base[6];
} SbBasesSnapshot;
/* pulse: count in low byte, hit part in 8..10, GU enemy ID in 16..31.
 * No guest addresses cross the service boundary. */

typedef struct {
    RmInterfaceHeader header;
    int (*resolve)(const SbRequest *in, SbSnapshot *out);
} SbRules;
static inline int sb_levels_valid(const uint8_t *v){
    for (unsigned i=0;i<SB_LEVELS;i++) if(v[i]>3) return 0;
    return v[SB_HELLION]<=1 && v[SB_BERSERK]<=2 &&
           (v[SB_REDIRECTION]==0 || v[SB_REDIRECTION]==2);
}

/* Independent optional query. A v1 rules client and provider do not have to
 * know this table. Read once using the slot/revision/departure from DEPART. */
#define SB_EQUIPMENT "sunbreak.equipment"
typedef struct {
    uint32_t size, slot, weapon, revision, departure;
    int32_t attack, affinity, defense, resist[5];
} SbEquipmentSnapshot;
typedef struct {
    RmInterfaceHeader header;
    int (*read)(const SbSnapshot *rules, SbEquipmentSnapshot *out);
} SbEquipment;
