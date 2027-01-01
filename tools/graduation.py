"""Build a private planner database from a local reader. No game data in git."""
import argparse
import json
import re
import textwrap
from pathlib import Path
import struct
import sys

PARTS = ['db','head','chest','arm','waist','leg','charm','flower','gem','rampage']
BASE = "data/define/player/"
SYSTEM = "data/system/contentsidsystem/"
FLOWER = SYSTEM+"lvbuffcage/normal/"
TABLES = dict(db=BASE+"weapon/dualblades/dualbladesbasedata",
              armor=BASE+"armor/armorbasedata", buildup=SYSTEM+"armor/armorbuilduptabledata",
              flower=FLOWER+"normallvbuffcagebasedata")
NAMES = {k:BASE+"armor/"+k+"/a_"+k for k in PARTS[1:6]}
NAMES.update(db=BASE+"weapon/dualblades/dualblades",gem=BASE+"equip/decorations/decorations",
             rampage=BASE+"equip/hyakuryudeco/hyakuryudeco",skill=BASE+"skill/plequipskill/playerskill",
             flower=FLOWER+"lvbuffcage")
SHEETS = dict(common=(256,512),cmn_equipicon=(256,512),lobby_common=(512,512),
              message_window=(256,512),cmn_icon=(512,1024),common_mr=(256,256),
              cmn_icon_mr=(512,1024))


def decode(raw, dims, dest):
    """Read a single BC7 mip with power-of-two GOB block height from TEX 28."""
    from PIL import Image
    w,h = dims
    if (struct.unpack_from("<4sIHH",raw)!=(b"TEX\0",28,w,h) or
        struct.unpack_from("<I",raw,16)[0]!=99 or struct.unpack_from("<Q",raw,40)[0]!=56 or
        len(raw)!=56+w*h):
        raise ValueError(dest)
    gob=min(16,h//32)
    if not gob or gob&(gob-1) or h%(gob*32):
        raise ValueError(dims)
    blocks = bytearray()
    for y in range(h//4):
        for x in range(w//4):
            offset = 56+((y//(8*gob))*(w//16)*gob+x//4*gob+y//8%gob)*512
            offset += x%4//2*256+y%8//2*64+y%2*16+x%2*32
            blocks.extend(raw[offset:offset+16])
    Image.frombytes('RGBA',dims,bytes(blocks),'bcn',7).save(dest)


EXTRA = {
    "gem": "player/equip/decorations/decorationsbasedata",
    "rampage": "player/equip/hyakuryudeco/hyakuryudecobasedata",
    "skill": "player/skill/plequipskill/plequipskillbasedata",
    "meld": "lobby/facility/alchemy/alchemyplskilltable",
}

def scalar(obj):
    if hasattr(obj, "values"):
        return [scalar(value) for value in obj.values]
    return getattr(obj, "value", obj)


def load(out,loose,reasy):
    if loose:
        def read_entries(paths):
            for k,v in paths.items():
                yield k,v,(loose/v).read_bytes()
    else:
        from sunbreak_ui_layout import read_entries, ROOT
        reasy = reasy or ROOT/'.tools/reasy-8c35b7c/source'
    sys.path.insert(0,str(reasy))
    from file_handlers.msg.msg_handler import MsgHandler
    from file_handlers.rsz.rsz_file import RszFile
    from utils.type_registry import TypeRegistry
    registry = TypeRegistry(str(reasy/'resources/data/dumps/rszmhrise.json'))
    paths = {k:v+'.user.2' for k,v in TABLES.items()}
    paths.update({k:'data/define/'+v+'.user.2' for k,v in EXTRA.items()})
    for name, base in NAMES.items():
        variants = ('','_mr') if name in ('gem','skill') else ('',) if name=='flower' else ('_mr',)
        for tag in variants:
            paths['n'+name+tag] = base+'_name'+tag+'.msg.539100710'
    paths.update({k:'gui/80_texture/'+k+'_iam.tex.28' for k in SHEETS})
    for section in ('explain','detail'):
        for suffix in ('','_mr'):
            paths['n'+section+suffix]=NAMES['skill']+'_'+section+suffix+'.msg.539100710'
    tables = {}
    for k,_,raw in read_entries(paths):
        if k in SHEETS:
            decode(raw,SHEETS[k],out/(k+'.png'))
        elif k.startswith('n'):
            h=MsgHandler()
            h.read(raw)
            if k.startswith(('nexplain','ndetail','nskill')):
                tables[k+'_ids']=[r['name'] for r in h.entries]
            tables[k]=[[r['content'][13],r['content'][1]] for r in h.entries]
        else:
            r=RszFile()
            r.type_registry=registry
            r.game_version='mhrise'
            r.filepath=paths[k]
            r.read(raw)
            tables[k]=[{n:scalar(v) for n,v in row.items()}
                       for row in r.parsed_elements.values() if len(row)>1]
    return tables


def slots(counts):
    values = [i for i,n in enumerate(counts,1) for _ in range(n)]
    if len(values)>3:
        raise ValueError(counts)
    return sorted(values,reverse=True)


def collect(t):
    skills={}
    parts=[[] for _ in PARTS]
    descriptions={}
    for suffix in ('','_mr'):
        for kind in ('nexplain','ndetail'):
            key=kind+suffix
            for label,pair in zip(t[key+'_ids'],t[key]):
                if not any('#Rejected' in v for v in pair):
                    descriptions[label.removesuffix('_MR')]=pair
    for s in t['skill']:
        k=s['_Id']
        label=t['nskill'][k] if k<112 else t['nskill_mr'][k-112]
        prefix=t['nskill_ids'][k] if k<112 else t['nskill_mr_ids'][k-112]
        prefix=prefix.removesuffix('_Name')
        cap=s['_MaxLevel']+1
        text=[descriptions[prefix+'_Explain']]
        text.extend(descriptions[f'{prefix}_{level:02d}_Detail'] for level in range(cap))
        skills[k]=dict(name=label,cap=cap,text=text)

    def add(part,key,label,**fields):
        if not all(label) or any('#Rejected' in v for v in label):
            return
        if any(k not in skills or not 1<=lv<=skills[k]['cap'] for k,lv in fields.get('skills',[])):
            raise ValueError((label,fields))
        parts[part].append(dict(id=key,name=label,**fields))

    for r in t['db']:
        key=r['_Id']&65535
        if r['_RareType']==9 and r['_Atk']>0 and key>=300:
            add(0,key,t['ndb_mr'][key-300],attack=r['_Atk'],affinity=r['_CriticalRate'],
                defense=r['_DefBonus'],holes=slots(r['_SlotNumList']),
                special=sum(slots(r['_HyakuryuSlotNumList'])),sharp=r['_SharpnessValList'],
                takumi=r['_TakumiValList'],
                element=[r['_MainElementType'],r['_MainElementVal'],r['_SubElementType'],r['_SubElementVal']])
    for r in t['armor']:
        part=(r['_Id']>>20)&15
        key=r['_Id']&65535
        if r['_IsValid'] and r['_Rare']==9 and r['_DefVal'] and key>=300:
            levels=[v for v in t['buildup'] if v['_TableType']==r['_BuildupTable']]
            limit=max(v['_LimitLv'] for v in levels)
            if any(v['_UpVal']!=2 for v in levels):
                raise ValueError('unexpected upgrade curve')
            add(part,key,t['n'+PARTS[part]+'_mr'][key-300],sex=r['_SexualEquipable'],
                level=limit,defense=r['_DefVal']+2*(limit-1),holes=slots(r['_DecorationsNumList']),
                resist=[r['_'+n+'RegVal'] for n in ('Fire','Water','Thunder','Ice','Dragon')],
                skills=[(k,n) for k,n in zip(r['_SkillList'],r['_SkillLvList']) if k and n])
    for r in t['meld']:
        if r['_Patturn']==10 and r['_GradePickRate'][0]:
            k=r['_SkillId']
            lv=max((i for i,v in enumerate(r['_Skill1RateList'],1) if v),default=0)
            if lv:
                add(6,k,skills[k]['name'],skills=[(k,lv)],holes=[2,1])
    for r in t['flower']:
        if r['_Rarity']==6:
            k=r['_Id']&65535
            add(7,k,t['nflower'][k],limits=r['_StatusBuffLimit'][:4])
    for r in t['gem']:
        k=r['_Id']
        label=t['ngem'][k] if k<=109 else t['ngem_mr'][k-109]
        add(8,k,label,size=r['_DecorationLv'],skills=[(i,n) for i,n in zip(
            r['_SkillIdList'],r['_SkillLvList']) if i and n])
    for r in t['rampage']:
        k=r['_Id']&65535
        add(9,k,t['nrampage_mr'][k],size=r['_SlotType'],db=r['_WeaponEquipFlag'][9],
            effect=r['_HyakuryuSkillId'])
    for p,rows in enumerate(parts):
        rows.sort(key=lambda a:a['id'])
        if not rows or len(set(a['id'] for a in rows))!=len(rows):
            raise ValueError(PARTS[p])
        if p>=8:
            for a in rows:
                if '【'+str(a['size'])+'】' not in a['name'][0]:
                    raise ValueError(a)
    return skills,parts


def emit(out,skills,parts):
    def val(v):
        if isinstance(v,(list,tuple)):
            return '{'+(','.join(map(val,v)) or '0')+'}'
        if isinstance(v,str):
            return json.dumps(v,ensure_ascii=False)
        return str(int(v))
    import zlib
    # Only the pre-existing identity/order and loadout fields affect
    # plan indices. Preserve the v1.1 fingerprint across derived metadata.
    identity=[[{k:v for k,v in row.items() if k!="takumi"} for row in rows] for rows in parts]
    fingerprint=zlib.crc32(json.dumps(identity,sort_keys=True).encode())
    for row in parts[0]:
        if (len(row["sharp"])!=7 or len(row["takumi"])!=4 or
                any(x<0 for x in row["sharp"]+row["takumi"]) or
                not 0<sum(row["sharp"])<=400):
            raise ValueError("Invalid sharpness bands")
    lines=[f"#define PLAN_VERSION {fingerprint}u","#define PLAN_TAKUMI 1",'static const Skill planSkills[SKILLS]={']
    for k,s in skills.items():
        lines.append(f"[{k}]="+val([s['name'],s['cap']])+',')
    lines+=['};','static const Name planText[SKILLS][8]={']
    def wrap(value,lang):
        text=re.sub(r'<[^>]*>', '',value).strip()
        text=re.sub(r'[\r\n]+',' ' if lang else '',text)
        if lang:
            return '\n'.join(textwrap.wrap(text,width=42))
        return '\n'.join(text[i:i+22] for i in range(0,len(text),22))
    for k,s in skills.items():
        rows=[[wrap(v,i) for i,v in enumerate(pair)] for pair in s['text']]
        lines.append(f"[{k}]="+val(rows)+',')
    lines+=['};','static const Entry items[]={ [0]={.id=0},']
    for p,rows in enumerate(parts):
        for row in rows:
            lines.append('{.part='+str(p)+','+','.join('.'+k+'='+val(v) for k,v in row.items())+'},')
    lines+=['};']
    (out/'endgame.inc').write_text('\n'.join(lines)+'\n',encoding='utf8')
    (out/'catalog.json').write_text(json.dumps(dict(skills=skills,items=dict(zip(PARTS,parts))),
                                               ensure_ascii=False,indent=1),encoding='utf8')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('out',type=Path)
    parser.add_argument('--loose',type=Path,help='Local folder containing data/ and gui/')
    parser.add_argument('--reasy',type=Path,help='REasy source directory')
    args=parser.parse_args()
    if args.loose and not args.reasy:
        parser.error('--loose requires --reasy')
    out=args.out
    out.mkdir(exist_ok=False)
    skills,parts=collect(load(out,args.loose,args.reasy))
    emit(out,skills,parts)
    print(len(skills),dict(zip(PARTS,map(len,parts))),sum(a['db'] for a in parts[9]))
