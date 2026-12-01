#!/usr/bin/env python3
"""WARVA voxel V2.3: Bapak stepped voxel belly, original V2 Emak. hand-authored 16x16 surface textures, original game mesh ABI.
Run from WARVA root: python3 /path/to/warva_voxel_v23.py --install
After installation: python3 tools/build_characters.py
Requires Pillow.
"""
import argparse
import io
import json
import math
import os
from pathlib import Path
import struct
import sys
import tempfile
from PIL import Image, ImageDraw

T = 16
TILES = {}
FACES = []

def tile(name, base, paint=None):
    im = Image.new('RGB', (T,T), base)
    if paint: paint(ImageDraw.Draw(im))
    TILES[name] = im
    return name

def rect(d, coords, c): d.rectangle(coords, fill=c)
def color(c): return tuple(bytes.fromhex(c.lstrip('#')))

def cloth(name, base, shadow, deep, light, trim=None):
    def paint(d):
        rect(d,(0,0,2,15),shadow); rect(d,(0,10,1,15),deep)
        rect(d,(13,0,15,15),shadow); rect(d,(14,7,15,15),deep)
        rect(d,(3,1,6,3),light); rect(d,(4,4,5,6),light)
        rect(d,(10,6,12,10),shadow); rect(d,(9,10,11,13),shadow)
        rect(d,(0,14,15,15),deep)
        if trim: rect(d,(0,13,15,13),trim)
    return tile(name,base,paint)

# Palette is intentionally constrained. One painted texel = one detail cluster.
skin='#efbd87'; skin_s='#ce8b60'; skin_d='#ad6949'; skin_l='#ffdab0'
ink='#382521'; hair='#432b26'; hair_l='#674438'; cream='#f3dfb4'

def skin_paint(d):
    rect(d,(0,0,1,15),skin_s); rect(d,(14,0,15,15),skin_s)
    rect(d,(0,12,15,15),skin_s); rect(d,(3,0,12,1),skin_l)
    rect(d,(0,14,2,15),skin_d); rect(d,(13,14,15,15),skin_d)
tile('skin',skin,skin_paint); tile('skin_shadow',skin_s); tile('skin_light',skin_l)

def face(name, female=False):
    def paint(d):
        rect(d,(0,0,15,1),skin_s)
        rect(d,(0,2,0,13),skin_s); rect(d,(15,2,15,13),skin_s)
        rect(d,(0,13,2,15),skin_s); rect(d,(13,13,15,15),skin_s)
        rect(d,(3,0,12,1),skin_l)
        # Eyebrows and broad, two-tone eyes. No white rectangular borders.
        for x in (3,10):
            rect(d,(x,4,x+3,4),hair)
            rect(d,(x,6,x+3,6),ink)
            rect(d,(x,7,x+3,8),'#fff0ce')
            rect(d,(x+1,7,x+2,9),'#72503e')
            rect(d,(x+1,7,x+1,8),ink)
            rect(d,(x+2,7,x+2,7),'#fff8df')
            rect(d,(x,9,x+3,9),skin_s)
        rect(d,(7,9,8,10),skin_s); rect(d,(7,9,7,9),skin_l)
        if female:
            rect(d,(2,10,3,11),'#d99477'); rect(d,(12,10,13,11),'#d99477')
            rect(d,(7,12,8,12),'#99524b'); rect(d,(6,12,6,12),skin_d)
            rect(d,(9,12,9,12),skin_d)
        else:
            rect(d,(5,11,10,11),hair); rect(d,(4,12,6,12),hair)
            rect(d,(9,12,11,12),hair); rect(d,(7,12,8,12),skin_s)
            rect(d,(7,13,8,13),'#824b38')
        rect(d,(6,15,9,15),skin_l)
    return tile(name,skin,paint)
face('bapak_face'); face('emak_face',True)
cloth('peci','#342e31','#262127','#1d1b21','#59505a')
cloth('peci_band','#4e4245','#312b30','#211e23','#776269')
cloth('hair',hair,'#352522','#261b1b',hair_l)
cloth('shirt','#78905a','#536e43','#3b5034','#a6b879')
cloth('shirt_side','#657b4e','#465e3b','#30442d','#8ca36a')
cloth('shirt_cuff','#435b39','#32472f','#263827','#819960')
cloth('hijab','#bd6144','#92432f','#6c3028','#e78a61')
cloth('hijab_side','#a64d37','#81382d','#58291f','#d97754')
cloth('hijab_edge','#d47a52','#9b4936','#6a3429','#f0a477')
cloth('dress','#36796c','#24554d','#193b37','#64a392')
cloth('dress_side','#2d675d','#224a45','#153933','#549184')
cloth('sandal','#69482f','#503623','#33261c','#a0784b')
cloth('sole','#463329','#35251e','#281d19','#765439')

def batik(d):
    # Large, intentional diagonal stair-step motifs, not tiny random speckle.
    for y in range(2,13):
        for x in range(16):
            v=(x-2*(y//2))%8
            if v in (0,1): d.point((x,y), fill='#e5ad59')
            elif v==2: d.point((x,y),fill='#b9773d')
            elif v in (5,6) and y%4 in (0,1): d.point((x,y),fill='#9c5b35')
    rect(d,(0,0,15,1),'#442d29'); rect(d,(0,13,15,13),'#c98c4b')
    rect(d,(0,14,15,15),'#442d29')
tile('batik','#75432d',batik)
cloth('batik_side','#75432d','#57362a','#3f2924','#ae7041')
cloth('batik_hem','#9b6038','#70432e','#432a24','#d59a56')

def floral(d):
    for x,y in ((3,4),(11,3),(7,10),(14,12)):
        for a,b in ((0,-1),(-1,0),(1,0),(0,1)):
            d.point((x+a,y+b),fill='#ead7a6')
        d.point((x,y),fill='#e3ae58')
    rect(d,(0,0,1,15),'#24554d'); rect(d,(14,0,15,15),'#24554d')
    rect(d,(0,14,15,15),'#193b37')
tile('floral','#36796c',floral)

def apron(d):
    rect(d,(0,0,1,15),'#c2a678'); rect(d,(14,0,15,15),'#b89a6d')
    rect(d,(2,0,13,1),'#fff0c8'); rect(d,(3,3,5,6),'#fff0c8')
    rect(d,(4,8,11,13),'#c4a87b'); rect(d,(5,8,10,8),'#fff0c8')
    rect(d,(5,9,10,12),'#e4cda0'); rect(d,(0,14,15,15),'#a98b62')
tile('apron','#ead5aa',apron)
cloth('apron_strap','#e9d3a7','#c1a475','#a48860','#fff0c8')

# Each quad gets its own full 16x16 UV tile (front/side/back/top separately).
# All triangles are outward-wound, +Z front, +Y up; walking part IDs 1..4.
def box(x0,y0,z0,x1,y1,z1,tex,part=0,front=None,side=None,top=None,back=None,bottom=None):
    assert x1>x0 and y1>y0 and z1>z0
    v=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),
       (x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    # corners are ordered lower-left, lower-right, upper-right, upper-left
    # in the face's outward-facing local view. UV origin is image top-left.
    uv=[(0,1),(1,1),(1,0),(0,0)]
    for ids,t in [((1,0,3,2),back or tex),((4,5,6,7),front or tex),
                  ((0,4,7,3),side or tex),((5,1,2,6),side or tex),
                  ((7,6,2,3),top or tex),((0,1,5,4),bottom or tex)]:
        for ix in ((0,1,2),(0,2,3)):
            FACES.append((tuple(v[ids[i]] for i in ix),t,part,tuple(uv[i] for i in ix)))

def feet():
    for s in (-1,1):
        x=s*.16; p=1 if s<0 else 2
        box(x-.10,.065,-.085,x+.10,.35,.10,'skin',p)
        box(x-.13,.0,-.115,x+.13,.075,.23,'sole',p)
        box(x-.12,.074,.045,x+.12,.125,.16,'sandal',p)
        box(x-.112,.074,-.101,x+.112,.13,-.045,'sandal',p)

def arms(female=False):
    for s in (-1,1):
        p=3 if s<0 else 4; x=s*.37
        sleeve='dress' if female else 'shirt'; side='dress_side' if female else 'shirt_side'
        box(x-.105,1.06,-.115,x+.105,1.37,.125,sleeve,p,side=side)
        x=s*.40
        box(x-.082,.88,-.088,x+.082,1.07,.10,sleeve if female else 'skin',p)
        box(x-.09,.85,-.095,x+.09,.93,.105,'apron_strap' if female else 'skin_shadow',p)
        box(x-.10,.68,-.10,x+.10,.86,.12,'skin',p,top='skin_light')
        # Thumb block on inner edge, same animation part.
        tx=x-s*.085
        box(tx-.035,.74,.095,tx+.035,.83,.16,'skin',p)

def head(female=False):
    # Broad voxel head; stepped jaw and ears give the silhouette volume.
    box(-.34,1.51,-.25,.34,1.60,.27,'skin',front='skin_shadow')
    box(-.39,1.60,-.29,.39,2.13,.29,'skin',front='emak_face' if female else 'bapak_face',side='skin',top='skin_light')
    for s in (-1,1):
        x=s*.407
        box(x-.055,1.72,-.10,x+.055,1.88,.12,'skin',side='skin_shadow')
    if female:
        box(-.425,1.51,-.345,.425,2.16,-.24,'hijab',side='hijab_side')
        box(-.43,2.08,-.33,.43,2.22,.33,'hijab',side='hijab_side')
        box(-.34,2.22,-.27,.34,2.31,.27,'hijab',top='hijab_edge')
        for s in (-1,1):
            x=s*.39
            box(x-.075,1.62,-.27,x+.075,2.11,.318,'hijab',side='hijab_side')
            box(x-.105,1.43,-.27,x+.105,1.66,.26,'hijab_side',front='hijab_edge')
        box(-.26,2.04,.29,.26,2.12,.335,'hijab_edge')
        box(-.28,1.40,-.25,.28,1.54,.25,'hijab_side',front='hijab_edge')
    else:
        box(-.395,2.04,-.30,.395,2.12,.305,'hair')
        box(-.398,1.88,-.32,.398,2.10,-.25,'hair')
        for s in (-1,1):
            x=s*.37
            box(x-.04,1.89,-.05,x+.04,2.06,.303,'hair')
        box(-.43,2.09,-.33,.43,2.15,.33,'peci_band')
        box(-.405,2.15,-.31,.405,2.28,.31,'peci')
        box(-.35,2.28,-.26,.35,2.32,.26,'peci')

# Large pixel clusters painted over the entire front, not per voxel.
def belly_shirt(d):
    rect(d,(0,0,15,15),'#78905a')
    rect(d,(0,0,2,15),'#536e43'); rect(d,(13,0,15,15),'#536e43')
    rect(d,(4,3,9,4),'#a6b879'); rect(d,(3,5,8,7),'#a6b879')
    rect(d,(0,11,2,15),'#3b5034'); rect(d,(13,10,15,15),'#3b5034')
    rect(d,(3,12,5,13),'#536e43'); rect(d,(10,12,12,13),'#536e43')
    rect(d,(0,14,15,15),'#3b5034')
tile('shirt_belly','#78905a',belly_shirt)

def voxel_belly():
    # Every face is axis-aligned. The stepped profile is made of full voxels,
    # with internal faces removed, never a sphere or a smooth ring mesh.
    dx=dz=.085; dy=.09; ybase=.72
    layers=[(4,-3,4),(5,-4,6),(6,-4,8),(6,-4,8),
            (5,-4,7),(4,-3,5),(4,-3,3),(3,-2,2)]
    cells=set()
    for y,(half,back,front) in enumerate(layers):
        for x in range(-half,half):
            edge=min(x+half,half-1-x)
            cut=2 if edge==0 and half>=5 else (1 if edge==0 else 0)
            for z in range(back+min(cut,1),front-cut):
                cells.add((x,y,z))
    specs=[((-1,0,0),(0,4,7,3),'shirt_side'),
           ((1,0,0),(5,1,2,6),'shirt_side'),
           ((0,-1,0),(0,1,5,4),'shirt_cuff'),
           ((0,1,0),(7,6,2,3),'shirt'),
           ((0,0,-1),(1,0,3,2),'shirt_side'),
           ((0,0,1),(4,5,6,7),'shirt_belly')]
    for x,y,z in sorted(cells):
        a,b,c=x*dx,ybase+y*dy,z*dz; A,B,C=(x+1)*dx,ybase+(y+1)*dy,(z+1)*dz
        vs=[(a,b,c),(A,b,c),(A,B,c),(a,B,c),(a,b,C),(A,b,C),(A,B,C),(a,B,C)]
        for (nx,ny,nz),ids,tex in specs:
            if (x+nx,y+ny,z+nz) in cells: continue
            def uv(p):
                px,py,pz=p
                u=(px+6*dx)/(12*dx) if nx==0 else (pz+4*dz)/(12*dz)
                v=(1-(py-ybase)/(8*dy)) if ny==0 else (1-(pz+4*dz)/(12*dz))
                return (max(0,min(1,u)),max(0,min(1,v)))
            for tri in ((0,1,2),(0,2,3)):
                ps=tuple(vs[ids[i]] for i in tri)
                FACES.append((ps,tex,0,tuple(uv(p) for p in ps)))

def bapak_arms():
    for s in (-1,1):
        p=3 if s<0 else 4; x=s*.45
        box(x-.115,1.08,-.135,x+.115,1.37,.15,'shirt',p,side='shirt_side')
        x=s*.55
        box(x-.09,.91,-.10,x+.09,1.11,.115,'skin',p)
        box(x-.10,.88,-.105,x+.10,.95,.12,'skin_shadow',p)
        box(x-.11,.73,-.10,x+.11,.90,.14,'skin',p,top='skin_light')
        tx=x-s*.085
        box(tx-.037,.79,.116,tx+.037,.86,.175,'skin',p)

def bapak():
    FACES.clear(); feet()
    box(-.375,.251,-.28,.375,.77,.34,'batik',side='batik_side',back='batik')
    box(-.39,.25,-.295,.39,.31,.355,'batik_hem')
    voxel_belly()
    box(-.14,1.41,-.12,.14,1.53,.12,'skin_shadow')
    box(-.13,1.37,.168,.13,1.42,.19,'shirt_cuff')
    bapak_arms(); head(); return list(FACES)

def emak():
    FACES.clear(); feet()
    box(-.34,.26,-.25,.34,.72,.25,'floral',side='dress_side')
    box(-.30,.72,-.23,.30,1.34,.23,'dress',side='dress_side')
    box(-.24,1.34,-.18,.24,1.43,.19,'dress')
    box(-.14,1.41,-.12,.14,1.53,.12,'hijab_side')
    box(-.35,.26,-.26,.35,.31,.26,'dress_side')
    box(-.30,.68,-.235,.30,.75,.255,'apron_strap')
    box(-.26,.44,.252,.26,.91,.28,'apron')
    box(-.18,.91,.23,.18,1.23,.266,'apron_strap',front='apron')
    for x in (-.13,.13): box(x-.04,1.18,.20,x+.04,1.38,.26,'apron_strap')
    arms(True); head(True); return list(FACES)

MODELS={'bapak':bapak(),'emak':emak()}
COLS=8; W=COLS*T; H=math.ceil(len(TILES)/COLS)*T
ATLAS=Image.new('RGB',(W,H)); IDX={}
for i,(name,im) in enumerate(TILES.items()):
    IDX[name]=i; ATLAS.paste(im,((i%COLS)*T,(i//COLS)*T))

def atlas_uv(name,local):
    i=IDX[name]; u,v=local
    return ((i%COLS*T+.5+u*(T-1))/W,(i//COLS*T+.5+v*(T-1))/H)

def normal(ps):
    a,b,c=ps; u=[b[i]-a[i] for i in range(3)]; v=[c[i]-a[i] for i in range(3)]
    n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]); l=math.sqrt(sum(x*x for x in n))
    return tuple(x/l for x in n)

def glb(path, name, faces, png):
    pos=[]; norms=[]; uv=[]
    for ps,t,part,local in faces:
        pos.extend(ps); norms.extend([normal(ps)]*3); uv.extend(atlas_uv(t,x) for x in local)
    chunks=[b''.join(struct.pack('<3f',*p) for p in pos),b''.join(struct.pack('<3f',*p) for p in norms),b''.join(struct.pack('<2f',*p) for p in uv),png]
    views=[]; data=b''
    for i,ch in enumerate(chunks):
        views.append({'buffer':0,'byteOffset':len(data),'byteLength':len(ch),**({'target':34962} if i<3 else {})}); data+=ch; data+=b'\0'*(-len(data)%4)
    access=[{'bufferView':i,'componentType':5126,'count':len(pos),'type':kind} for i,kind in enumerate(['VEC3','VEC3','VEC2'])]
    access[0].update(min=[min(p[i] for p in pos) for i in range(3)],max=[max(p[i] for p in pos) for i in range(3)])
    doc={'asset':{'version':'2.0','generator':'WARVA Voxel V2.3'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':name,'mesh':0}], 'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'TEXCOORD_0':2},'material':0}]}], 'materials':[{'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1}}], 'textures':[{'sampler':0,'source':0}], 'samplers':[{'magFilter':9728,'minFilter':9728,'wrapS':33071,'wrapT':33071}], 'images':[{'bufferView':3,'mimeType':'image/png'}], 'buffers':[{'byteLength':len(data)}], 'bufferViews':views,'accessors':access}
    js=json.dumps(doc,separators=(',',':')).encode(); js+=b' '*(-len(js)%4)
    path.write_bytes(struct.pack('<III',0x46546c67,2,28+len(js)+len(data))+struct.pack('<II',len(js),0x4e4f534a)+js+struct.pack('<II',len(data),0x004e4942)+data)

def generate(root):
    root=Path(root); textures=root/'assets/characters/textures'; models=root/'assets/characters/models'; src=root/'src'
    for p in (textures,models,src): p.mkdir(parents=True,exist_ok=True)
    buf=io.BytesIO(); ATLAS.save(buf,format='PNG'); png=buf.getvalue(); (textures/'character-pixel-atlas.png').write_bytes(png)
    hdr=['// Generated by tools/build_characters.py — WARVA Voxel V2.3','#pragma once','namespace warva {','struct ModelFace { float p[9]; float color[3]; int part; float uv[6]; };',f'inline constexpr int characterAtlasWidth={W}, characterAtlasHeight={H};','inline constexpr unsigned char characterAtlasPixels[]={'+','.join(map(str,ATLAS.tobytes()))+'};']
    def nums(xs): return ','.join(f'{v:.6f}f' for v in xs)
    for name,fs in MODELS.items():
        glb(models/(name+'.glb'),name,fs,png); hdr.append(f'inline constexpr ModelFace {name}Model[]={{')
        for ps,t,part,uv in fs:
            rgb=TILES[t].getpixel((8,8)); coords=[atlas_uv(t,x) for x in uv]
            hdr.append('{{'+nums(v for p in ps for v in p)+'},{'+nums(v/255 for v in rgb)+'},'+str(part)+',{'+nums(v for p in coords for v in p)+'}},')
        hdr.append('};'); print(name,len(fs),'triangles')
    hdr.append('}'); (src/'CharacterModels.h').write_text('\n'.join(hdr)+'\n',encoding='utf-8')

OLD_LIGHT='const float light=.86f+.14f*std::floor(diffuse*3)/3;'
NEW_LIGHT='const float light=.57f+.43f*std::floor(std::clamp(diffuse,0.0f,1.0f)*3.0f+0.0001f)/3.0f;'
OLD_DIFF='std::abs((-.35f*n.x+.65f*n.y+.68f*n.z)/len)'
NEW_DIFF='std::max(0.0f,(-.35f*n.x+.65f*n.y+.68f*n.z)/len)'

def install(root):
    root=Path(root); gen=root/'tools/build_characters.py'; raster=root/'src/CharacterRaster.h'
    if not gen.is_file() or not raster.is_file() or not (root/'CMakeLists.txt').is_file():
        raise SystemExit('Run from the WARVA repository root; no files changed.')
    old=raster.read_text(); new=old
    if OLD_LIGHT in new and OLD_DIFF in new:
        new=new.replace(OLD_LIGHT,NEW_LIGHT).replace(OLD_DIFF,NEW_DIFF).replace('Soft quantized lighting, without triangulation noise on curved clothes.','Voxel lighting: four discrete directional light levels.')
    elif NEW_LIGHT not in new or NEW_DIFF not in new:
        raise SystemExit('CharacterRaster.h differs from the audited version; no files changed.')
    paths=['assets/characters/textures/character-pixel-atlas.png','assets/characters/models/bapak.glb','assets/characters/models/emak.glb','src/CharacterModels.h','tools/build_characters.py','src/CharacterRaster.h']
    with tempfile.TemporaryDirectory(prefix='warva-v2-') as td:
        stage=Path(td); generate(stage)
        (stage/'tools').mkdir(); (stage/'tools/build_characters.py').write_bytes(Path(__file__).read_bytes()); (stage/'src/CharacterRaster.h').write_text(new)
        originals={p:(root/p).read_bytes() if (root/p).exists() else None for p in paths}
        try:
            for p in paths:
                dest=root/p; dest.parent.mkdir(parents=True,exist_ok=True); dest.write_bytes((stage/p).read_bytes())
        except BaseException:
            for p,b in originals.items():
                if b is not None: (root/p).write_bytes(b)
                else: (root/p).unlink(missing_ok=True)
            raise
    print('Installed Voxel V2.3. Review git diff; rebuild with cmake --build build -j.')

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--install',action='store_true'); p.add_argument('--root',type=Path,default=None); args=p.parse_args()
    if args.install: install(args.root or Path.cwd())
    else: generate(args.root or Path(__file__).resolve().parents[1])
if __name__=='__main__': main()
