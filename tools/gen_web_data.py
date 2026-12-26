import re, json, pathlib
files=[pathlib.Path('src/data.cpp'),pathlib.Path('src/sequel_part2.cpp'),pathlib.Path('src/sequel_part3.cpp')]
def unq(s):
    try: return bytes(s,'utf-8').decode('unicode_escape')
    except Exception: return s.replace('\\"','"').replace('\\n','\n')
def unq_keep(s):
    return s.replace('\\"','"').replace('\\n','\n').replace('\\\\','\\')
# dialogues from D() macro
dialogues={}
for f in files:
    src=f.read_text(encoding='utf-8')
    for m in re.finditer(r'(?:P2D|P3D)\(\{([^}]*)\},\s*\{(.*?)\n\s*\}\);', src, re.S):
        vm=re.search(r'(\w+)\s*=\s*$', src[:m.start()])
        var=vm.group(1) if vm else 'P'
        cast=[x.strip() for x in m.group(1).split(',') if x.strip()]
        lines=[]
        for lm in re.finditer(r'\{\s*(SP_\w+|H_\w+)\s*,\s*u8"(.*?)"\s*\}', m.group(2), re.S):
            lines.append({'sp':lm.group(1),'text':unq_keep(lm.group(2))})
        dialogues[var]={'cast':cast,'lines':lines,'id':var}
    if f.name=='data.cpp':
        for m in re.finditer(r'\bD\((DLG_\w+),\s*\{([^}]*)\},\s*\{(.*?)\n\s*\}\);', src, re.S):
            name, cast_s, body = m.group(1), m.group(2), m.group(3)
            cast=[x.strip() for x in cast_s.split(',') if x.strip()]
            lines=[]
            for lm in re.finditer(r'\{\s*(SP_\w+|H_\w+)\s*,\s*u8"(.*?)"\s*\}', body, re.S):
                lines.append({'sp': lm.group(1), 'text': unq_keep(lm.group(2))})
            dialogues[name]={'cast':cast,'lines':lines,'id':name}
# stages
stages=[]
for f in files:
    src=f.read_text(encoding='utf-8')
    for m in re.finditer(r'STAGES\.push_back\(\{\s*(\d+),\s*u8"(.*?)",\s*u8"(.*?)",\s*u8"(.*?)",\s*(true|false),\s*\{(.*?)\n\s*\}\}\);', src, re.S):
        sid=int(m.group(1)); kicker=unq_keep(m.group(2)); title=unq_keep(m.group(3)); quote=unq_keep(m.group(4)); combat=(m.group(5)=='true'); body=m.group(6)
        beats=[]
        for bm in re.finditer(r'\b(DB|WB|BB|FB|EB|CB|HB)\(([^\n]*?)\),?\s*(?=\n|$)', body):
            kind=bm.group(1); args=bm.group(2).strip().rstrip(',')
            if kind=='HB':
                # HB(scene, kind, arg, serial, tier, objective)
                parts=[]; rest=args
                # split first 5 C args then object string
                m2=re.match(r'([^,]+),\s*([^,]+),\s*([^,]+),\s*([^,]+),\s*([^,]+),\s*u8"(.*?)"\s*$', rest, re.S)
                if not m2: continue
                b={'kind':'chest','scene':m2.group(1).strip(),'chestKind':int(m2.group(2).strip()),'chestArg':(int(m2.group(3)) if m2.group(3).strip().lstrip('-').isdigit() else {'TAL_DODGE_CD':0,'TAL_DODGE_IFRAME':1,'TAL_QTE_WINDOW':2,'TAL_SKILL_DMG':3,'TAL_HP':4}.get(m2.group(3).strip(),0)),'serial':int(m2.group(4).strip()),'tier':int(m2.group(5).strip()),'objective':unq_keep(m2.group(6))}
                beats.append(b); continue
            om=re.search(r'u8"(.*?)"\s*$', args, re.S)
            obj=unq_keep(om.group(1)) if om else ''
            pre=args[:om.start()].strip().rstrip(',').strip() if om else args
            parts=[x.strip() for x in pre.split(',') if x.strip()]
            km={'DB':'dialogue','WB':'wave','BB':'boss','FB':'fx','EB':'end','CB':'cg'}[kind]
            b={'kind':km,'scene':parts[0] if len(parts)>0 else 'SC_PROLOGUE','objective':obj}
            if kind=='DB': b['dlg']=parts[1] if len(parts)>1 else ''
            elif kind=='WB': b['wave']=parts[1] if len(parts)>1 else ''
            elif kind=='BB': b['boss']=parts[1] if len(parts)>1 else ''
            elif kind=='FB': b['fx']=parts[1] if len(parts)>1 else ''
            elif kind=='CB': b['cg']=parts[1] if len(parts)>1 else 'CG_BRIDGE'
            beats.append(b)
        stages.append({'id':sid,'kicker':kicker,'title':title,'quote':quote,'combat':combat,'beats':beats})
stages.sort(key=lambda s:s['id'])
out={'dialogues':dialogues,'stages':stages}
pathlib.Path('web/data.js').write_text('// Auto-generated from src/data.cpp + src/sequel_part2.cpp + src/sequel_part3.cpp by tools/gen_web_data.py\nwindow.GAME_DATA = '+json.dumps(out, ensure_ascii=False, indent=1)+';\n', encoding='utf-8')
print('dialogues', len(dialogues), 'stages', len(stages), 'beats', sum(len(s['beats']) for s in stages))
for s in stages: print(s['id'],s['title'],len(s['beats']),s['combat'])
