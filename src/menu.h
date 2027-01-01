/* Controller and immutable input snapshot for the Sunbreak views. No game
 * addresses cross the thread boundary. A row indexes a visible list of keys. */
#pragma once
#include "vault.h"
enum View {
    ROOT, ARMORY, BROWSE, PICK_CHARM, SLOT_PARTS, SLOTS, PICK_GEM, BOOKS, MOVE_ROWS, MOVE_OPTIONS,
    SKILL_LIST, COMBINATIONS, OVERWRITE, CATEGORIES, RECIPES, ASK
};
enum { STACK=7, NOTE=224, LABEL=112 };
enum { PART_INFO, GEAR_SKILLS, BASIC, HUNTER_STATS, SCROLL_RED, SCROLL_BLUE };
enum {
    ACCEPT=0x2000, CANCEL=0x4000, OPEN=0x1000, ALT=0x8000, UP=0x10, RIGHT=0x20,
    DOWN=0x40, LEFT=0x80, L=0x100, R=0x200, ZL=0x400, ZR=0x800
};
typedef struct { enum View view; unsigned index,detail; } Location;
typedef struct {
    Gear gear;
    Vault vault;
    Piece current_piece;
    Outfit inspected;
    unsigned reader,zh,depth,part,hole,kit,category,recipe,detail,breakdown;
    unsigned book,move,options,inspect_part,one_part,as_skill;
    Location trail[STACK];
    unsigned choice[SKILLS],count;
    char notice[NOTE];
} BoxMenu;
static const Name kinds[KIND_COUNT]={
    {"双刀","Dual Blades"},{"头部","Head"},{"身体","Chest"},{"腕部","Arms"},
    {"腰部","Waist"},{"脚部","Legs"},{"护石","Talisman"},
    {"装饰品","Decoration"},{"百龙装饰品","Rampage Decoration"}
};
static const Name commands[]={
    {"装备一览","Equipment Info"},{"更换装备","Change Equipment"},
    {"装卸装饰品","Set Decorations"},{"更换护石","Change Talisman"},
    {"变更替换技","Change Switch Skills"},{"装备个人组合","Equipment Loadouts"},
    {"技能详情","Skill Info"},
#if SB_TEST_UNLOCK
    {"一键解锁试用","Try All Accessories"},
#endif
};
static const Name crafts[]={{"生产护石","Forge Talismans"},{"生产装饰品","Forge Decorations"},
                            {"生产百龙装饰品","Forge Rampage Decorations"}};
static const char *name(const BoxMenu *m,Name n){return m->zh?n.zh:n.en;}
static const char *item_name(const BoxMenu *m,unsigned key){
    return known(key)?name(m,catalog[key].name):m->zh?"空":"Empty";
}
static const char *piece_name(const BoxMenu *m,const Outfit *o,unsigned i){
    if(i==CHARM&&o->charm)return item_name(m,o->charm);
    const Piece *g=m->gear.piece+i;
    return g->label[0]?g->label:m->zh?"未装备":"Unequipped";
}
static unsigned jewel_at(const Outfit *o,unsigned part,unsigned j){
    return j==SOCKETS?o->rampage:o->gem[part][j];
}
static const NativeGem *original(const BoxMenu *m,const Outfit *o,unsigned part,unsigned j){
    if(j>=SOCKETS||(part==CHARM&&o->charm)||!m->gear.piece[part].original[j].id)return NULL;
    return &m->gear.piece[part].original[j];
}
static Location *here(BoxMenu *m){return m->trail+m->depth;}
static enum View view(const BoxMenu *m){return m->trail[m->depth].view;}
static unsigned index_of(const BoxMenu *m){return m->trail[m->depth].index;}
static unsigned active(const BoxMenu *m){return view(m)==BROWSE?index_of(m):m->count?m->choice[index_of(m)]:0;}
static unsigned collect_skills(const Stats *s,unsigned *ids){
    unsigned n=0;
    for(unsigned level=7;level;level--)
        for(unsigned id=1;id<SKILLS;id++)if(s->level[id]==level)ids[n++]=id;
    return n;
}
static unsigned part_of(const BoxMenu *m){
    if(view(m)==ARMORY||view(m)==SLOT_PARTS)return active(m);
    if(view(m)==PICK_CHARM)return CHARM;
    return m->part;
}
static void list_choices(BoxMenu *m,const Profile *p){
    const Outfit *o=&p->db.outfit;
    unsigned n=0;
    m->count=0;
    switch(view(m)){
    case ROOT:n=m->reader?1:sizeof commands/sizeof *commands;break;
    case BROWSE:m->count=m->vault.total;break;
    case BOOKS:n=2;break;
    case MOVE_ROWS:n=SB_ACTIONS;break;
    case MOVE_OPTIONS:n=m->options;break;
    case ARMORY:case SLOT_PARTS:n=PARTS;break;
    case PICK_CHARM:
        m->choice[m->count++]=0;
        for(unsigned i=1;i<CAPACITY;i++)if(p->stock[i]&&catalog[i].kind==CHARM)
            m->choice[m->count++]=i;
        break;
    case SLOTS:
        for(unsigned j=0;j<=SOCKETS;j++)
            if(socket_size(o,&m->gear,m->part,j))m->choice[m->count++]=j;
        break;
    case PICK_GEM:
        m->choice[m->count++]=0;
        if(original(m,o,m->part,m->hole))m->choice[m->count++]=NO_GEM;
        for(unsigned i=1;i<CAPACITY;i++)if(p->stock[i]&&catalog[i].kind>=JEWEL){
            Profile test=*p;
            if(socket_gem(&test,&m->gear,m->part,m->hole,i))m->choice[m->count++]=i;
        }
        break;
    case SKILL_LIST:{
        Stats s;calculate(&m->gear,&m->inspected,&s);
        if(m->one_part)for(unsigned id=1;id<SKILLS;id++)
            if(!s.source[m->inspect_part][id])s.level[id]=0;
        m->count=collect_skills(&s,m->choice);
        break;
    }
    case COMBINATIONS:n=SETS;break;
    case OVERWRITE:case ASK:n=2;break;
    case CATEGORIES:n=3;break;
    case RECIPES:
        for(unsigned i=1;i<CAPACITY;i++)if(known(i)&&catalog[i].kind==CHARM+m->category)
            m->choice[m->count++]=i;
        break;
    }
    for(unsigned i=0;i<n;i++)m->choice[m->count++]=i;
    if(index_of(m)>=m->count)here(m)->index=0;
}
static void begin_menu(BoxMenu *m,const Hunter *h,unsigned zh,enum View page){
    *m=(BoxMenu){.zh=zh,.detail=HUNTER_STATS,.gear=h->gear};
    here(m)->view=page;
    list_choices(m,&h->profile);
}
static int push(BoxMenu *m,const Profile *p,enum View page,unsigned index){
    if(m->depth+1>=STACK)return 0;
    here(m)->detail=m->detail;
    m->trail[++m->depth]=(Location){page,index,0};
    list_choices(m,p);
    if(m->count)return 1;
    m->depth--;list_choices(m,p);
    return 0;
}
static int pop(BoxMenu *m,const Profile *p){
    if(!m->depth)return 0;
    m->depth--;m->detail=here(m)->detail;
    list_choices(m,p);
    return 1;
}
static unsigned find_choice(BoxMenu *m,unsigned key){
    for(unsigned i=0;i<m->count;i++)if(m->choice[i]==key)return i;
    return 0;
}
/* Preview, X skill details and A all use the same equip operation on a copy. */
static int browse_piece(BoxMenu *m){
    unsigned i=index_of(m);
    if(i>=m->vault.total)return 0;
    box_page(&m->vault,m->part,i);
    const Candidate *c=m->vault.page+i%ROWS;
    m->gear.piece[m->part]=c->valid?c->item:m->current_piece;
    return c->valid;
}
static int preview(const BoxMenu *m,Profile *p){
    unsigned k=active(m);
    switch(view(m)){
    case BROWSE:
        if(!m->vault.page[index_of(m)%ROWS].valid)return 0;
        if(m->part==CHARM&&!change_charm(p,&m->gear,0))return 0;
        reconcile(&p->db.outfit,&m->gear);
        return 1;
    case PICK_CHARM:return change_charm(p,&m->gear,k);
    case PICK_GEM:return socket_gem(p,&m->gear,m->part,m->hole,k);
    case COMBINATIONS:return combo(p,&m->gear,k,0);
    case SKILL_LIST:p->db.outfit=m->inspected;return 1;
    case RECIPES:case ASK:{
        unsigned key=view(m)==ASK?m->recipe:k;
        if(catalog[key].kind!=CHARM)return 0;
        p->stock[key]=1;
        return change_charm(p,&m->gear,key);
    }
    default:return 0;
    }
}
static int notify_menu(BoxMenu *m,const char *zh,const char *en,int result){
    snprintf(m->notice,sizeof m->notice,"%s",m->zh?zh:en);
    return result;
}
static int show_skills(BoxMenu *m,const Profile *p){
    Profile temp=*p;
    preview(m,&temp);
    m->inspected=temp.db.outfit;
    m->breakdown=m->one_part=0;
    enum View page=view(m);
    m->inspect_part=PARTS;
    if(page==ARMORY||page==BROWSE||page==SLOT_PARTS||page==SLOTS||page==PICK_CHARM||page==PICK_GEM)
        m->inspect_part=part_of(m);
    if(m->inspect_part<PARTS){
        m->one_part=1;
        if(push(m,p,SKILL_LIST,0))return 1;
        m->one_part=0;
    }
    if(push(m,p,SKILL_LIST,0))return 1;
    return notify_menu(m,"未发动技能。","No active skills.",0);
}
static int saved(BoxMenu *m,Hunter *h,Profile *p,unsigned back){
    if(!apply(h,*p))return notify_menu(m,"保存失败，保留原设置。","Save failed. No changes applied.",0);
    while(back--&&m->depth)pop(m,p);
    list_choices(m,p);
    return h->sandbox?notify_menu(m,"试用中，变更不会保存。","Trial active. Changes will be discarded.",2):
        notify_menu(m,"已保存。出发时锁定配装。","Saved. Loadout locks on departure.",2);
}
static int open_charm(BoxMenu *m,const Profile *p){
    if(!push(m,p,PICK_CHARM,0))return 0;
    here(m)->index=find_choice(m,p->db.outfit.charm);
    m->detail=PART_INFO;
    return 1;
}
static int open_box(BoxMenu *m,const Profile *p,unsigned part){
    if(!box_scan(&m->vault,part))
        return notify_menu(m,"装备箱内没有对应装备。","No matching items in the equipment box.",0);
    if(!push(m,p,BROWSE,0))return 0;
    m->current_piece=m->gear.piece[part];
    m->part=part;m->detail=PART_INFO;
    browse_piece(m);
    return 1;
}
static int change_part(BoxMenu *m,int prev){
    Vault next={0};
    for(unsigned i=1;i<PARTS;i++){
        unsigned part=(m->part+(prev?PARTS-i:i))%PARTS;
        if(!box_scan(&next,part))continue;
        m->gear.piece[m->part]=m->current_piece;
        m->current_piece=m->gear.piece[part];m->part=part;
        m->vault=next;m->count=next.total;here(m)->index=0;
        browse_piece(m);return 3;
    }
    return 0;
}
static int confirm(BoxMenu *m,Hunter *h){
    if(!editable(h)||!m->count)return 0;
    Profile next=h->profile;
    const Profile *p=&h->profile;
    unsigned k=active(m);
    switch(view(m)){
    case ROOT:
        switch(k){
        case 0:if(!push(m,p,ARMORY,0))return 0;m->detail=PART_INFO;return 1;
        case 1:return open_box(m,p,WEAPON);
        case 2:if(!push(m,p,SLOT_PARTS,0))return 0;m->detail=PART_INFO;return 1;
        case 3:return open_charm(m,p);
        case 4:
            if(!h->scrolls.present)return notify_menu(m,"双刀尚未提供替换技。","Switch skill list unavailable.",0);
            if(!push(m,p,BOOKS,h->scrolls.active))return 0;
            m->detail=SCROLL_RED+h->scrolls.active;return 1;
        case 5:return push(m,p,COMBINATIONS,0);
        case 6:return show_skills(m,p);
#if SB_TEST_UNLOCK
        case 7:
            if(!toggle_trial(h))return 0;
            reconcile(&h->profile.db.outfit,&m->gear);
            return h->sandbox?notify_menu(m,"已解锁全部护石与装饰品。试用不写入文件。","Trial started. All accessories available until discarded.",1):
                              notify_menu(m,"已退出试用，恢复原配装。","Trial discarded. Previous loadout restored.",1);
#endif
        }
        return 0;
    case ARMORY:
        if(k==CHARM)return open_charm(m,p);
        return open_box(m,p,k);
    case BROWSE:{
        Piece live={0};
        if(!m->vault.page[k%ROWS].valid||!box_row(&live,m->vault.slot[k],m->part)||
           memcmp(&live,&m->gear.piece[m->part],sizeof live))
            return notify_menu(m,"装备已变化。请重新选择。","Equipment changed. Reopen the list.",0);
        return -3;
    }
    case SLOT_PARTS:
        m->part=k;
        if(push(m,p,SLOTS,0))return 1;
        return notify_menu(m,"该装备没有插槽。","This item has no slots.",0);
    case SLOTS:
        m->hole=k;
        if(!push(m,p,PICK_GEM,0))return 0;
        here(m)->index=find_choice(m,jewel_at(&p->db.outfit,m->part,k));
        m->detail=HUNTER_STATS;
        return 1;
    case PICK_CHARM:case PICK_GEM:
        return preview(m,&next)&&saved(m,h,&next,1);
    case COMBINATIONS:
        if(!(p->db.sets>>k&1u))return notify_menu(m,"请先按 Y 登记组合。","Press Y to register a loadout.",0);
        if(!preview(m,&next))return notify_menu(m,"装备不符。请先在 GU 换上原组合的装备。","Match the GU equipment before applying this loadout.",0);
        return saved(m,h,&next,0);
    case OVERWRITE:
        if(k)return pop(m,p)?2:0;
        if(!combo(&next,&m->gear,m->kit,1))return 0;
        return saved(m,h,&next,1);
    case CATEGORIES:
        m->category=k;
        return push(m,p,RECIPES,0);
    case RECIPES:
        m->recipe=k;
        return push(m,p,ASK,1);
    case ASK:{
        if(k)return pop(m,p)?2:0;
        read_materials(&h->gear);
        memcpy(m->gear.material,h->gear.material,sizeof m->gear.material);
        enum Receipt receipt=craft(h,m->recipe);
        pop(m,p);
        switch(receipt){
        case CRAFT_OK:return notify_menu(m,"生产完成。","Forging complete.",2);
        case MISSING:return notify_menu(m,"道具箱内没有所需原珠。","Required jewel missing from your item box.",0);
        case FULL:return notify_menu(m,"持有数量已达上限。","You already hold the maximum.",0);
        default:return notify_menu(m,"未能生产，保留原设置。","Could not forge. No changes applied.",0);
        }
    }
    case BOOKS:m->book=k;return push(m,p,MOVE_ROWS,0);
    case MOVE_ROWS:
        m->move=k;m->options=h->scrolls.count[k];
        return push(m,p,MOVE_OPTIONS,action_index(p,&h->scrolls,m->book,k));
    case MOVE_OPTIONS:
        return set_action(&next,m->book,m->move,k+1)&&saved(m,h,&next,1);
    case SKILL_LIST:m->breakdown^=1;return 1;
    }
    return 0;
}
static unsigned page_rows(const BoxMenu *m){
    return view(m)==SKILL_LIST?12u:8u;
}
static unsigned page_count(const BoxMenu *m){
    if(view(m)==ROOT)return m->reader?4:3;
    if(view(m)==ARMORY||view(m)==BROWSE||view(m)==SLOT_PARTS||view(m)==SLOTS||view(m)==PICK_CHARM)return 5;
    return 3;
}
static unsigned page_key(const BoxMenu *m,unsigned index){
    static const unsigned gear[]={PART_INFO,GEAR_SKILLS,HUNTER_STATS,SCROLL_RED,SCROLL_BLUE};
    static const unsigned hunter[]={BASIC,HUNTER_STATS,SCROLL_RED,SCROLL_BLUE};
    unsigned n=page_count(m);
    return n==4?hunter[index]:gear[index+5-n];
}
static unsigned page_index(const BoxMenu *m){
    for(unsigned i=0;i<page_count(m);i++)if(page_key(m,i)==m->detail)return i;
    return 0;
}
static int flip(BoxMenu *m,int next){
    unsigned n=page_count(m);
    m->detail=page_key(m,(page_index(m)+(next?1:n-1))%n);
    return 3;
}
static int move_selection(BoxMenu *m,const Profile *p,unsigned dir){
    if(!m->count||!dir||(dir&(dir-1)))return 0;
    unsigned at=index_of(m);
    int prev=dir==UP||dir==LEFT||dir==L;
    if(dir==L||dir==R){
        if(view(m)==BROWSE)return change_part(m,prev);
        if(view(m)==SKILL_LIST){
            if(m->inspect_part>=PARTS)return 0;
            unsigned id=active(m);
            m->one_part^=1;list_choices(m,p);
            if(!m->count){m->one_part^=1;list_choices(m,p);return 0;}
            here(m)->index=find_choice(m,id);
            return 3;
        }
        if(view(m)==RECIPES){
            m->category=(m->category+(prev?2:1))%3;
            m->trail[m->depth-1].index=m->category;
            list_choices(m,p);here(m)->index=0;return 3;
        }
        return flip(m,!prev);
    }
    if((dir==LEFT||dir==RIGHT)&&m->count>page_rows(m)){
        unsigned per=page_rows(m),pages=(m->count+per-1)/per;
        here(m)->index=((at/per+(prev?pages-1:1))%pages)*per;
    }else here(m)->index=(at+(prev?m->count-1:1))%m->count;
    if(view(m)==BROWSE)browse_piece(m);
    if(view(m)==BOOKS)m->detail=SCROLL_RED+active(m);
    return 3;
}
/* The read-only main menu has no path to confirm(), even for simultaneous
 * button presses. -2 hands the same selection to the stock GU command. */
static inline int read_page(BoxMenu *m,const Profile *p,unsigned keys){
    if(keys&CANCEL)return pop(m,p)?2:-1;
    if(keys&ALT)return -2;
    unsigned dir=keys&(UP|DOWN|LEFT|RIGHT|L|R);
    if(view(m)==SKILL_LIST){
        if(keys&(ACCEPT|OPEN)){m->breakdown^=1;return 1;}
        return move_selection(m,p,dir);
    }
    if(keys&OPEN){
        int gear=view(m)!=ARMORY;
        here(m)->view=gear?ARMORY:ROOT;
        here(m)->index=0;
        m->detail=gear?PART_INFO:BASIC;
        list_choices(m,p);
        return 1;
    }
    if(keys&ACCEPT)return show_skills(m,p);
    if(view(m)==ARMORY&&(dir==UP||dir==DOWN))return move_selection(m,p,dir);
    if(keys&(ZL|ZR|LEFT|RIGHT|L|R))return flip(m,keys&(ZR|RIGHT|R));
    return 0;
}
static int operate(BoxMenu *m,Hunter *h,unsigned keys){
    unsigned direction=keys&(UP|DOWN|LEFT|RIGHT|L|R);
    const Profile *p=&h->profile;
    if(!keys||(!editable(h)&&!(keys&CANCEL)))return 0;
    m->notice[0]=0;
    if(keys&CANCEL){
        if(view(m)==BROWSE)m->gear.piece[m->part]=m->current_piece;
        return pop(m,p)?2:-1;
    }
    if(keys&ACCEPT)return confirm(m,h);
    if(view(m)==ASK||view(m)==OVERWRITE)return move_selection(m,p,direction&(UP|DOWN|LEFT|RIGHT));
    if(keys&(ZL|ZR))return view(m)==SKILL_LIST?0:flip(m,keys&ZR);
    if((keys&OPEN)&&view(m)==SKILL_LIST){m->breakdown^=1;return 1;}
    if((keys&OPEN)&&view(m)!=CATEGORIES&&view(m)!=BOOKS&&view(m)!=MOVE_ROWS&&view(m)!=MOVE_OPTIONS)
        return show_skills(m,p);
    if(keys&ALT){
        Profile next=*p;
        if(view(m)==MOVE_ROWS||view(m)==MOVE_OPTIONS){
            unsigned move=view(m)==MOVE_ROWS?active(m):m->move;
            return set_action(&next,m->book,move,0)&&saved(m,h,&next,view(m)==MOVE_OPTIONS);
        }
        if(view(m)==SLOTS){
            if(!socket_gem(&next,&m->gear,m->part,active(m),0))return 0;
            return saved(m,h,&next,0);
        }
        if(view(m)==COMBINATIONS){
            m->kit=active(m);
            if(p->db.sets>>m->kit&1u)return push(m,p,OVERWRITE,1);
            return combo(&next,&m->gear,m->kit,1)&&saved(m,h,&next,0);
        }
        if(view(m)==RECIPES||view(m)==PICK_GEM){m->as_skill^=1;return 1;}
    }
    return move_selection(m,p,direction);
}
