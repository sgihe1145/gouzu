#!/usr/bin/env python3
import os, shutil, subprocess, re, sys
PREFIX='/data/data/com.termux/files/usr'
LIBDIR=PREFIX+'/lib'
OUT='apk_build/lib/arm64-v8a'
SYSTEM={'libc.so','libm.so','libdl.so','liblog.so','libandroid.so','libEGL.so','libGLESv1_CM.so','libGLESv2.so','libaaudio.so','libOpenSLES.so','libstdc++.so','libz.so','libc++.so','libnativewindow.so','libsync.so','libvulkan.so','libmediandk.so','libOpenMAXAL.so','libjnigraphics.so'}
SEEDS=['libpangocairo-1.0.so.0','libcairo.so.2','libpango-1.0.so.0','libfontconfig.so','libfreetype.so','libgobject-2.0.so.0','libglib-2.0.so.0','libharfbuzz.so','libpixman-1.so','libpng16.so','libexpat.so.1','libfribidi.so','libgraphite2.so','libffi.so']
def needed(path):
    try:
        out=subprocess.check_output(['readelf','-d',path],stderr=subprocess.DEVNULL).decode('utf8','ignore')
    except Exception: return []
    return re.findall(r'\(NEEDED\)\s+Shared library: \[(.*?)\]',out)
def find_lib(name):
    cands=[name]
    if '.so' in name: cands.append(name.split('.so')[0]+'.so')
    for c in cands:
        p=os.path.join(LIBDIR,c)
        if os.path.exists(p): return os.path.realpath(p)
    return None
def base_name(name):
    if '.so' not in name: return name+'.so'
    return name.split('.so')[0]+'.so'
seen={}
queue=list(SEEDS)
while queue:
    name=queue.pop(0)
    if name in seen or name in SYSTEM: continue
    p=find_lib(name)
    if not p:
        print('WARN missing', name); continue
    seen[name]=p
    for nd in needed(p):
        if nd not in seen and nd not in SYSTEM: queue.append(nd)
mp={n:base_name(n) for n in seen}
# duplicate base check
rev={}
for n,b in mp.items(): rev.setdefault(b,[]).append(n)
for b,ns in rev.items():
    if len(ns)>1: print('COLLISION', b, ns)
os.makedirs(OUT, exist_ok=True)
# remove old bundled libs except libgouzu.so
for f in os.listdir(OUT):
    if f!='libgouzu.so' and f.endswith('.so'): os.remove(os.path.join(OUT,f))
for name,p in sorted(seen.items()):
    dst=os.path.join(OUT, mp[name])
    shutil.copy2(p,dst)
    subprocess.check_call(['patchelf','--set-soname',mp[name],dst])
    subprocess.check_call(['patchelf','--remove-rpath',dst])
    for nd in needed(dst):
        if nd in mp and mp[nd]!=nd:
            subprocess.check_call(['patchelf','--replace-needed',nd,mp[nd],dst])
        elif nd not in mp and nd not in SYSTEM and not nd.startswith('libgouzu'):
            print('UNRESOLVED in', name, '->', nd)
# patch libgouzu.so
so=os.path.join(OUT,'libgouzu.so')
subprocess.check_call(['patchelf','--remove-rpath',so])
extra={'libEGL.so.1':'libEGL.so','libGLESv1_CM.so.1':'libGLESv1_CM.so','libGLESv2.so.2':'libGLESv2.so'}
for nd in needed(so):
    new=None
    if nd in mp: new=mp[nd]
    elif nd in extra: new=extra[nd]
    if new and new!=nd:
        subprocess.check_call(['patchelf','--replace-needed',nd,new,so])
# verify
bad=[]
for f in os.listdir(OUT):
    p=os.path.join(OUT,f)
    for nd in needed(p):
        if nd in SYSTEM: continue
        if not os.path.exists(os.path.join(OUT,nd)): bad.append((f,nd))
print('bundled libs:',len(os.listdir(OUT)),'total MB: %.1f'%(sum(os.path.getsize(os.path.join(OUT,f)) for f in os.listdir(OUT))/1048576))
print('unresolved:',bad[:10], 'count', len(bad))
print('libgouzu NEEDED:', needed(so))
