/* Model for the two village facilities. No native pointer is retained by the
 * renderer. A cursor always refers to the currently visible set of keys. */
#pragma once
enum View {
    ROOT, STYLES, MANAGE, ARMORY, PICK_ITEM, ALL_ITEMS, SUIT, SLOT_PARTS, SLOTS, PICK_GEM,
    BOOKS, MOVE_ROWS, MOVE_OPTIONS,
    SKILL_LIST, PRESETS, COMBINATIONS, KIT, OVERWRITE, CATEGORIES, RECIPES, ASK
};
enum { STACK=7, NOTE=224, LABEL=112 };
enum { PART_INFO, GEAR_SKILLS, BASIC, HUNTER_STATS, SCROLL_RED, SCROLL_BLUE };
enum {
    ACCEPT=0x2000, CANCEL=0x4000, OPEN=0x1000, ALT=0x8000, UP=0x10, RIGHT=0x20,
    DOWN=0x40, LEFT=0x80, L=0x100, R=0x200, ZL=0x400, ZR=0x800
};
typedef struct { enum View view; unsigned index; } Location;
typedef struct {
    Outfit inspected;
    unsigned reader,zh,depth,part,hole,kit,category,recipe,detail,breakdown;
    unsigned book,move,options,inspect_part,one_part,as_skill,compare;
    unsigned turn,sheathed;
    int tilt;
    Location trail[STACK];
    unsigned choice[CAPACITY],count;
    char notice[NOTE];
} BoxMenu;
static const Name kinds[KIND_COUNT]={
    {"双刀","Dual Blades"},{"头部","Head"},{"身体","Chest"},{"腕部","Arms"},
    {"腰部","Waist"},{"脚部","Legs"},{"护石","Talisman"},
    {"装饰品","Decoration"},{"百龙装饰品","Rampage Decoration"}
};
static const Name styles[]={{"跟随个人设置","Personal"},{"GU","GU"},{"曙光","Sunbreak"}};
static const Name crafts[]={{"生产双刀","Forge Dual Blades"},{"生产防具","Forge Armor"},
                           {"生产护石","Forge Talismans"},{"生产装饰品","Forge Decorations"}};
static const char *name(const BoxMenu *m,Name n){return m->zh?n.zh:n.en;}
static const char *item_name(const BoxMenu *m,unsigned key){
    if(!known(key))return m->zh?"空":"Empty";
    const Item *g=&catalog[key];
    return name(m,g->family?armor_title[key-6]:g->name);
}
static unsigned jewel_at(const Outfit *o,unsigned key){
    return key==SOCKETS?o->rampage:o->gem[key/4][key%4];
}
static unsigned hole_size(const Outfit *o,unsigned key){
    const Item *item=catalog+o->part[key/4];
    return key==SOCKETS?item->special:item->hole[key%4];
}
static int blade_skill_id(unsigned id){
    for(unsigned i=0;i<SB_LEVELS;i++)if(blade_skill[i]==id)return 1;
    return 0;
}
static int supported_level(const Stats *s,unsigned id){
    return id==1||id==6||(blade_skill_id(id)&&(id!=122||s->level[id]>=2));
}
static Location *here(BoxMenu *m){return m->trail+m->depth;}
static enum View view(const BoxMenu *m){return m->trail[m->depth].view;}
static int model_page(const BoxMenu *m){
    enum View page=view(m);
    return !m->reader&&(page==ARMORY||page==PICK_ITEM||page==ALL_ITEMS||page==SUIT||
                        (page==RECIPES&&m->category!=3));
}
static int turn_model(BoxMenu *m,unsigned held,unsigned pressed){
    if(!model_page(m))return 0;
    int right=!!(held&(1u<<21))-!!(held&(1u<<23));
    int vertical=!!(held&(1u<<20))-!!(held&(1u<<22));
    if(!right&&!vertical&&!(pressed&4))return 0;
    m->turn=(unsigned)((int)m->turn+144+right)%144u;
    if((vertical>0&&m->tilt<14)||(vertical<0&&m->tilt>-14))m->tilt+=vertical;
    if(pressed&4)m->sheathed^=1;
    return 1;
}
static unsigned index_of(const BoxMenu *m){return m->trail[m->depth].index;}
static unsigned active(const BoxMenu *m){return m->choice[index_of(m)];}
static unsigned collect_skills(const Stats *s,unsigned *ids){
    unsigned n=0;
    for(unsigned level=7;level;level--)
        for(unsigned id=1;id<SKILLS;id++)if(s->level[id]==level)ids[n++]=id;
    return n;
}
static unsigned category_of(unsigned id){
    unsigned kind=catalog[id].kind;
    return kind==WEAPON?0:kind<CHARM?1:kind==CHARM?2:3;
}
static int has_suit(const Profile *p,unsigned first){
    for(unsigned i=0;i<5;i++)if(!p->stock[first+i])return 0;
    return 1;
}
static void list_choices(BoxMenu *m,const Profile *p){
    const Outfit *o=&p->outfit;
    unsigned n=0;
    m->count=0;
    switch(view(m)){
    case ROOT:n=6;break;
    case STYLES:case MANAGE:n=3;break;
    case BOOKS:n=2;break;
    case MOVE_ROWS:n=SB_ACTIONS;break;
    case MOVE_OPTIONS:n=m->options;break;
    case ARMORY:n=PARTS+!m->reader;break;
    case SLOT_PARTS:n=PARTS;break;
    case ALL_ITEMS:
        for(unsigned i=1;i<CAPACITY;i++)if(p->stock[i]&&catalog[i].kind<=CHARM)
            m->choice[m->count++]=i;
        break;
    case PICK_ITEM:
        for(unsigned i=1;i<CAPACITY;i++)if(p->stock[i]&&catalog[i].kind==m->part)
            m->choice[m->count++]=i;
        break;
    case SUIT:
        for(unsigned i=6;i<=26;i+=5)if(has_suit(p,i))m->choice[m->count++]=i;
        break;
    case SLOTS:{
        const Item *item=catalog+o->part[m->part];
        for(unsigned j=0;j<SOCKETS;j++)if(item->hole[j])m->choice[m->count++]=m->part*4+j;
        if(m->part==WEAPON&&item->special)m->choice[m->count++]=SOCKETS;
        break;
    }
    case PICK_GEM:
        if(jewel_at(o,m->part*4+m->hole))m->choice[m->count++]=0;
        for(unsigned i=1;i<CAPACITY;i++)if(p->stock[i]&&catalog[i].kind>=JEWEL){
            Profile test=*p;
            if(socket_gem(&test,m->part,m->hole,i))m->choice[m->count++]=i;
        }
        break;
    case SKILL_LIST:{
        Stats s;calculate(&m->inspected,&s);
        if(m->one_part){
            unsigned j=m->inspect_part;
            uint8_t levels[SKILLS]={0};
            add_grants(levels,m->inspected.part[j]);
            if(j==WEAPON)add_grants(levels,m->inspected.rampage);
            for(unsigned h=0;h<SOCKETS;h++)add_grants(levels,m->inspected.gem[j][h]);
            for(unsigned id=1;id<SKILLS;id++)if(!levels[id])s.level[id]=0;
        }
        m->count=collect_skills(&s,m->choice);
        break;
    }
    case PRESETS:n=4+SB_TEST_UNLOCK;break;
    case COMBINATIONS:n=SETS;break;
    case KIT:case OVERWRITE:case ASK:n=2;break;
    case CATEGORIES:n=4;break;
    case RECIPES:
        for(unsigned i=1;i<CAPACITY;i++)if(known(i)&&category_of(i)==m->category)
            m->choice[m->count++]=i;
        break;
    }
    for(unsigned i=0;i<n;i++)m->choice[m->count++]=i;
    if(index_of(m)>=m->count)here(m)->index=0;
}
static void begin_menu(BoxMenu *m,const Profile *p,unsigned zh,enum View initial_page){
    *m=(BoxMenu){.zh=zh,.detail=HUNTER_STATS};
    here(m)->view=initial_page;
    list_choices(m,p);
}
static int push(BoxMenu *m,const Profile *p,enum View page,unsigned index){
    if(m->depth+1>=STACK)return 0;
    m->trail[++m->depth]=(Location){page,index};
    list_choices(m,p);
    if(m->count)return 1;
    m->depth--;
    list_choices(m,p);
    return 0;
}
static int pop(BoxMenu *m,const Profile *p){
    if(!m->depth)return 0;
    m->depth--;list_choices(m,p);
    return 1;
}
static unsigned find_choice(BoxMenu *m,unsigned key){
    for(unsigned i=0;i<m->count;i++)if(m->choice[i]==key)return i;
    return 0;
}
static unsigned part_of(const BoxMenu *m){
    if(view(m)==ALL_ITEMS)return catalog[active(m)].kind;
    if(view(m)==ARMORY||view(m)==SLOT_PARTS)return active(m)<PARTS?active(m):WEAPON;
    return m->part;
}
/* The same trial calculation drives comparison, the right-hand detail pane
 * and a confirmed change. A page flip or B never mutates a hunter. */
static int dress(Profile *p,unsigned first){
    if(!has_suit(p,first))return 0;
    for(unsigned i=0;i<5;i++)if(!equip(p,i+1,first+i))return 0;
    return 1;
}
static int preview(const BoxMenu *m,Profile *p){
    unsigned k=active(m);
    switch(view(m)){
    case PICK_ITEM:return equip(p,m->part,k);
    case ALL_ITEMS:return equip(p,catalog[k].kind,k);
    case PICK_GEM:return socket_gem(p,m->part,m->hole,k);
    case SUIT:return dress(p,k);
    case COMBINATIONS:return combo(p,k,0);
    case KIT:return k&&combo(p,m->kit,0);
    case RECIPES:case ASK:{
        unsigned key=view(m)==ASK?m->recipe:k;
        if(catalog[key].kind>CHARM)return 0;
        p->stock[key]=1;
        return equip(p,catalog[key].kind,key);
    }
    default:return 0;
    }
}
static int show_skills(BoxMenu *m,const Profile *p){
    Profile temp=*p;
    preview(m,&temp);
    m->inspected=temp.outfit;
    m->breakdown=m->one_part=0;
    enum View page=view(m);
    m->inspect_part=PARTS;
    if(page==ARMORY||page==PICK_ITEM||page==ALL_ITEMS||page==SLOT_PARTS||page==SLOTS)
        m->inspect_part=part_of(m);
    if(page==RECIPES)m->inspect_part=catalog[active(m)].kind;
    if(m->inspect_part<PARTS){
        m->one_part=1;
        if(push(m,p,SKILL_LIST,0))return 1;
        m->one_part=0;
    }
    return push(m,p,SKILL_LIST,0);
}
static int notify_menu(BoxMenu *m,const char *zh,const char *en,int result){
    snprintf(m->notice,sizeof m->notice,"%s",m->zh?zh:en);
    return result;
}
static int saved(BoxMenu *m,Hunter *h,Profile *p,unsigned back){
    int first=!h->profile.granted&&p->granted;
    if(!apply(h,*p))return notify_menu(m,"保存失败，保留原设置。","Save failed. No changes applied.",0);
    while(back){pop(m,p);back--;}
    list_choices(m,p);
    if(first)return notify_menu(m,"已领取炎火双刀、防具、护石、三颗装饰品和 5 张工票。","Starter kit, talisman, three jewels and five tickets received.",2);
    if(h->sandbox)return notify_menu(m,"试用中，变更不会保存。","Trial active. Changes will be discarded.",2);
    if(policy(p,h->flags)>=SB_STYLE&&!(h->flags&SB_GUILD))
        return notify_menu(m,"已保存。请在 GU 装备公会双刀使用曙光动作。","Saved. Equip Guild Dual Blades in GU to use Sunbreak moves.",2);
    return notify_menu(m,"已保存。战斗配置在出发时锁定。","Saved. Combat settings lock on departure.",2);
}
static int switch_tab(BoxMenu *m,const Profile *p);
static int confirm(BoxMenu *m,Hunter *h){
    if(!editable(h)||!m->count)return 0;
    Profile p=h->profile;
    unsigned k=active(m),back=0;
    switch(view(m)){
    case ROOT:
        if(!k){configure(&p,!p.gear,p.style);break;}
        if(k==1)return push(m,&p,STYLES,p.style);
        if(k==5)return push(m,&p,PRESETS,0);
        if(k==3){
            if(!h->scrolls.present)return notify_menu(m,"需要曙光双刀 v2.4。","Requires Sunbreak Dual Blades v2.4.",0);
            return push(m,&p,BOOKS,0);
        }
        if(!p.granted)return notify_menu(m,"请先切换到曙光装备，领取初始套装。","Enable Sunbreak gear first to receive your starter kit.",0);
        m->detail=PART_INFO;m->breakdown=0;
        if(k==4)return show_skills(m,&p);
        return push(m,&p,MANAGE,0);
    case MANAGE:
        m->detail=k==2?HUNTER_STATS:PART_INFO;
        return push(m,&p,k==0?ARMORY:k==1?SLOT_PARTS:COMBINATIONS,0);
    case BOOKS:
        if(!h->scrolls.present)return 0;
        m->book=k;m->detail=k?SCROLL_BLUE:SCROLL_RED;
        return push(m,&p,MOVE_ROWS,0);
    case MOVE_ROWS:
        if(!h->scrolls.present)return 0;
        m->move=k;m->options=h->scrolls.count[k];
        return push(m,&p,MOVE_OPTIONS,action_index(&p,&h->scrolls,m->book,k));
    case MOVE_OPTIONS:
        if(!h->scrolls.present||k>=h->scrolls.count[m->move]||
           !set_action(&p,m->book,m->move,k+1))return 0;
        if(!saved(m,h,&p,1))return 0;
        if(p.style!=SUNBREAK)return notify_menu(m,"替换技已登记。选择曙光战斗风格后生效。","Registered. Select Sunbreak combat style to use this skill.",2);
        return 2;
    case STYLES:configure(&p,p.gear,k);back=1;break;
    case ARMORY:
        if(k==PARTS)return push(m,&p,ALL_ITEMS,0);
        m->part=k;
        if(!push(m,&p,PICK_ITEM,0))return 0;
        here(m)->index=find_choice(m,p.outfit.part[k]);
        return 1;
    case SLOT_PARTS:
        m->part=k;
        return push(m,&p,SLOTS,0)||notify_menu(m,"这件装备没有可用的插槽。","This item has no slots.",0);
    case SLOTS:
        m->hole=k%4;
        if(!push(m,&p,PICK_GEM,0))return notify_menu(m,"没有匹配的装饰品。","No compatible decorations.",0);
        here(m)->index=find_choice(m,jewel_at(&p.outfit,k));
        return 1;
    case SUIT:case PICK_ITEM:case ALL_ITEMS:case PICK_GEM:
        if(!preview(m,&p))return 0;
        back=1;
        break;
    case SKILL_LIST:if(m->one_part)return switch_tab(m,&p);m->breakdown^=1;return 1;
    case PRESETS:
        if(!k){
            if(!p.granted)return notify_menu(m,"请先领取初始套装。","Claim a starter kit first.",0);
            m->detail=HUNTER_STATS;return push(m,&p,COMBINATIONS,0);
        }
#if SB_TEST_UNLOCK
        if(k==4){
            if(!toggle_trial(h))return 0;
            pop(m,&h->profile);
            if(h->sandbox)return notify_menu(m,"已临时解锁。重启或结束试用即恢复。","Trial unlocked. Restart or end trial to restore your profile.",2);
            return notify_menu(m,"已恢复试用前的配置。","Pre-trial settings restored.",2);
        }
#endif
        if(k>3)return 0;
        configure(&p,k==1,k==1?SUNBREAK:k==2?CLASSIC:PERSONAL);
        back=1;
        break;
    case COMBINATIONS:
        m->kit=k;
        return push(m,&p,KIT,(p.sets>>k)&1);
    case KIT:
        if(!k&&((p.sets>>m->kit)&1))return push(m,&p,OVERWRITE,0);
        if(!combo(&p,m->kit,!k))return notify_menu(m,"此处尚未保存配装。","No set saved in this slot.",0);
        back=1;break;
    case OVERWRITE:
        if(!k)return pop(m,&p);
        if(!combo(&p,m->kit,1))return 0;
        back=2;break;
    case CATEGORIES:
        if(!p.granted)return notify_menu(m,"请在道具箱启用曙光装备，领取初始套装。","Activate Sunbreak gear in your Item Box first.",0);
        m->category=k;m->detail=PART_INFO;
        return push(m,&p,RECIPES,0);
    case RECIPES:
        if(p.stock[k]>=limit(k))return notify_menu(m,"持有数已达上限。","Already at capacity.",0);
        if(p.tickets<price(k))return notify_menu(m,"工票不足。使用曙光装备以双刀完成任务可获得工票。","Not enough tickets. Clear a quest with SB gear and Dual Blades.",0);
        m->recipe=k;
        return push(m,&p,ASK,0);
    case ASK:
        if(!k)return pop(m,&p);
        if(craft(h,m->recipe)!=CRAFT_OK)
            return notify_menu(m,"制作失败，未扣除工票。","Craft failed. No tickets spent.",0);
        pop(m,&h->profile);
        return notify_menu(m,"生产完成，已收入曙光装备箱。","Forged and added to your equipment box.",2);
    }
    return saved(m,h,&p,back);
}
static int in_armor_grid(const BoxMenu *m){
    return (view(m)==PICK_ITEM&&m->part>=HEAD&&m->part<=LEGS)
        ||(view(m)==RECIPES&&m->category==1);
}
static unsigned page_rows(const BoxMenu *m){
    switch(view(m)){
    case PICK_GEM:return 8;
    case RECIPES:return m->category==1?5:m->category==3?8:7;
    case SKILL_LIST:return 12;
    default:return m->count;
    }
}
static int switch_tab(BoxMenu *m,const Profile *p){
    if(m->inspect_part>=PARTS){
        m->breakdown^=1;
        return 1;
    }
    unsigned id=active(m);
    m->one_part^=1;
    list_choices(m,p);
    if(!m->count){m->one_part^=1;list_choices(m,p);return 0;}
    here(m)->index=find_choice(m,id);
    m->breakdown=!m->one_part;
    return 1;
}
static unsigned page_count(const BoxMenu *m){
    if(view(m)==ARMORY&&m->reader)return 2;
    if(view(m)==ROOT||view(m)==BOOKS||view(m)==MOVE_ROWS||view(m)==MOVE_OPTIONS||
       view(m)==COMBINATIONS||view(m)==KIT||view(m)==OVERWRITE)return 4;
    return 5;
}
static unsigned page_key(const BoxMenu *m,unsigned index){
    static const unsigned gear[]={PART_INFO,GEAR_SKILLS,HUNTER_STATS,SCROLL_RED,SCROLL_BLUE};
    static const unsigned hunter[]={BASIC,HUNTER_STATS,SCROLL_RED,SCROLL_BLUE};
    return page_count(m)==4?hunter[index]:gear[index];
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
static int move_selection(BoxMenu *m,const Profile *p,unsigned direction){
    unsigned at=index_of(m),step=1;
    int prev=direction==UP||direction==LEFT||direction==L;
    if(view(m)==ALL_ITEMS){
        if(direction==UP||direction==DOWN){
            unsigned col=at%10,rows=(m->count+9-col)/10;
            here(m)->index=((at/10+(prev?rows-1:1))%rows)*10+col;
            return 1;
        }
        if(direction==L||direction==R)return 0;
    }
    if(in_armor_grid(m)&&view(m)==PICK_ITEM&&(direction==LEFT||direction==RIGHT)){
        unsigned first=active(m)-(m->part-HEAD);
        for(unsigned n=1;n<5;n++){
            unsigned col=(m->part-HEAD+(prev?5-n:n))%5;
            if(!p->stock[first+col])continue;
            m->part=HEAD+col;
            m->trail[m->depth-1].index=m->part;
            list_choices(m,p);
            here(m)->index=find_choice(m,first+col);
            return 1;
        }
        return 0;
    }
    if(direction==L||direction==R){
        if(view(m)==SUIT){here(m)->index=(at+(prev?m->count-1:1))%m->count;return 1;}
        if(view(m)==SKILL_LIST)return switch_tab(m,p);
        if(view(m)==ARMORY||view(m)==SLOT_PARTS){
            return flip(m,!prev);
        }
        if(view(m)==PICK_ITEM){
            m->part=(m->part+(prev?PARTS-1:1))%PARTS;
            m->trail[m->depth-1].index=m->part;
            list_choices(m,p);
            here(m)->index=find_choice(m,p->outfit.part[m->part]);
            return 1;
        }
        if(view(m)==RECIPES){
            m->category=(m->category+(prev?3:1))%4;
            m->trail[m->depth-1].index=m->category;
            list_choices(m,p);here(m)->index=0;return 1;
        }
        unsigned per=page_rows(m),pages=(m->count+per-1)/per;
        if(pages<=1)return 0;
        here(m)->index=((at/per+(prev?pages-1:1))%pages)*per;
        return 1;
    }
    if(view(m)==RECIPES&&m->category==1){
        if(direction==LEFT||direction==RIGHT){
            here(m)->index=at/5*5+(at%5+(prev?4:1))%5;return 1;
        }
        step=5;
    }
    if((direction==LEFT||direction==RIGHT)&&
       (view(m)==SKILL_LIST||view(m)==PICK_GEM||(view(m)==RECIPES&&m->category==3))&&
       m->count>page_rows(m)){
        unsigned per=page_rows(m),pages=(m->count+per-1)/per;
        here(m)->index=((at/per+(prev?pages-1:1))%pages)*per;
        return 1;
    }
    here(m)->index=(at+(prev?m->count-step:step))%m->count;
    return 1;
}
/* The read-only main menu has no path to confirm(), even for simultaneous
 * button presses. -2 hands the same selection to the stock GU command. */
static int read_page(BoxMenu *m,const Profile *p,unsigned keys){
    if(keys&CANCEL)return pop(m,p)?2:-1;
    if(keys&ALT)return -2;
    unsigned dir=keys&(UP|DOWN|LEFT|RIGHT|L|R);
    if(view(m)==SKILL_LIST){
        if(keys&(ACCEPT|OPEN)){if(m->one_part)return switch_tab(m,p);m->breakdown^=1;return 1;}
        return dir&&!(dir&(dir-1))&&move_selection(m,p,dir)?3:0;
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
    if(view(m)==ARMORY&&(dir==UP||dir==DOWN))return move_selection(m,p,dir)?3:0;
    if(keys&(ZL|ZR|LEFT|RIGHT|L|R))return flip(m,keys&(ZR|RIGHT|R));
    return 0;
}
/* Negative closes the facility, 0 is refusal, 1 confirm, 2 back, 3 move. */
static int operate(BoxMenu *m,Hunter *h,unsigned keys){
    unsigned direction=keys&(UP|DOWN|LEFT|RIGHT|L|R);
    const Profile *p=&h->profile;
    if(!keys||(!editable(h)&&!(keys&CANCEL)))return 0;
    m->notice[0]=0;
    if(keys&CANCEL){
        if(m->compare){m->compare=0;return 2;}
        if(!pop(m,p))return -1;
        if(view(m)==ROOT)m->detail=HUNTER_STATS;
        return 2;
    }
    if(keys&ACCEPT){
        if(m->compare){m->compare=0;return 2;}
        return confirm(m,h);
    }
    if(view(m)==ASK||view(m)==OVERWRITE){
        if(!direction)return 0;
        return move_selection(m,p,direction)?3:0;
    }
    if(m->compare&&(keys&(OPEN|L|R)))m->compare=0;
    if(keys&(ZL|ZR)){
        if((!p->granted&&view(m)!=MOVE_ROWS&&view(m)!=MOVE_OPTIONS)||view(m)==CATEGORIES)return 0;
        if(view(m)==SKILL_LIST||view(m)==PICK_GEM||view(m)==ROOT||view(m)==MANAGE||
           view(m)==BOOKS||view(m)==STYLES||view(m)==PRESETS||(view(m)==RECIPES&&m->category==3))return 0;
        return flip(m,keys&ZR);
    }
    if((keys&OPEN)&&(view(m)==PICK_GEM||(view(m)==RECIPES&&m->category==3))){
        m->as_skill^=1;return 1;
    }
    if((keys&OPEN)&&p->granted&&view(m)!=SKILL_LIST&&view(m)!=CATEGORIES&&
       view(m)!=BOOKS&&view(m)!=MOVE_ROWS&&view(m)!=MOVE_OPTIONS)return show_skills(m,p);
    if(keys&ALT){
        if(view(m)==MOVE_ROWS||view(m)==MOVE_OPTIONS){
            Profile next=*p;
            unsigned move=view(m)==MOVE_ROWS?active(m):m->move;
            if(!set_action(&next,m->book,move,0))return 0;
            if(!saved(m,h,&next,view(m)==MOVE_OPTIONS))return 0;
            return notify_menu(m,"该位置恢复跟随双刀 MOD。","This row now follows your standalone settings.",2);
        }
        if(view(m)==PICK_ITEM||view(m)==ALL_ITEMS||view(m)==SUIT||
           (view(m)==RECIPES&&m->category!=3)){
            m->compare^=1;return 1;
        }
        if(view(m)==ARMORY){
            unsigned part=active(m);
            if(part<HEAD||part>LEGS)part=HEAD;
            if(!push(m,p,SUIT,0))return 0;
            here(m)->index=find_choice(m,p->outfit.part[part]-(part-HEAD));
            return 1;
        }
        if(view(m)==SLOTS){
            Profile next=*p;
            unsigned pos=active(m);
            if(!jewel_at(&p->outfit,pos)||!socket_gem(&next,m->part,pos%4,0))return 0;
            return saved(m,h,&next,0)>0;
        }
        if(view(m)==ROOT&&p->granted){m->detail=PART_INFO;return push(m,p,ARMORY,0);}
        if(view(m)==SKILL_LIST)return switch_tab(m,p);
    }
    if(direction&&!(direction&(direction-1)))return move_selection(m,p,direction)?3:0;
    return 0;
}
