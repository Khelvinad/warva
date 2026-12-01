"""Generate original voxel / 3D-pixel WARVA character meshes and portable GLBs.

Run: python3 tools/build_characters.py  (requires Pillow).

Units: metres, Y up, +Z facing forward. Clothing motifs are discrete colored
surface cells plus a nearest-filtered UV pixel atlas embedded in each GLB.

Art direction: chunky voxel forms with a simple, readable face; Bapak keeps the
peci, moustache, sage shirt and batik sarong, Emak keeps the terracotta hijab,
teal floral dress and cream apron -- faithful to the reference sheet while
using the clean, low-resolution 3D-pixel language of voxel game characters.
"""
import json, math, struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# ------------------------------------------------------------------ palette --
SKIN        = (0.90, 0.66, 0.46)
SKIN_SHADE  = (0.75, 0.50, 0.33)
HAIR        = (0.12, 0.09, 0.08)
PECI        = (0.13, 0.12, 0.11)
PECI_LIGHT  = (0.22, 0.20, 0.18)
GREEN       = (0.48, 0.59, 0.38)
GREEN_DARK  = (0.34, 0.44, 0.27)
GREEN_LIGHT = (0.61, 0.70, 0.49)
BATIK_BG    = (0.40, 0.21, 0.11)
BATIK_MID   = (0.63, 0.36, 0.17)
BATIK_LITE  = (0.82, 0.54, 0.24)
TEAL        = (0.17, 0.39, 0.35)
TEAL_DARK   = (0.11, 0.28, 0.25)
FLOWER      = (0.93, 0.87, 0.70)
FLOWER_CTR  = (0.86, 0.70, 0.35)
RUST        = (0.70, 0.32, 0.23)
RUST_DARK   = (0.53, 0.22, 0.17)
RUST_LIGHT  = (0.81, 0.43, 0.30)
CREAM       = (0.95, 0.87, 0.68)
CREAM_DARK  = (0.83, 0.74, 0.54)
LEATHER     = (0.19, 0.13, 0.10)
INK         = (0.09, 0.07, 0.06)
WHITE       = (0.99, 0.97, 0.88)

faces = []

# ------------------------------------------------------------------ helpers --
def tri(a, b, c, color, part=0):
    faces.append((a, b, c, color, part))

def quad(a, b, c, d, color, part=0):
    tri(a, b, c, color, part)
    tri(a, c, d, color, part)

def box(cx, cy, cz, sx, sy, sz, color, part=0):
    x0, x1 = cx - sx / 2, cx + sx / 2
    y0, y1 = cy - sy / 2, cy + sy / 2
    z0, z1 = cz - sz / 2, cz + sz / 2
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    for ids in [(0, 3, 2, 1), (4, 5, 6, 7), (0, 4, 7, 3),
                (1, 2, 6, 5), (3, 7, 6, 2), (0, 1, 5, 4)]:
        quad(*(v[i] for i in ids), color, part)

def bevel(cx, cz, rings, color, part=0):
    """Octagonal-cross-section prism: a soft, rounded voxel mass."""
    outline = [(-0.70, 1), (0.70, 1), (1, 0.62), (1, -0.62),
               (0.70, -1), (-0.70, -1), (-1, -0.62), (-1, 0.62)]
    def pt(r, k):
        y, rx, rz = r
        x, z = outline[k % 8]
        return (cx + x * rx, y, cz + z * rz)
    for i in range(len(rings) - 1):
        for j in range(8):
            quad(pt(rings[i], j), pt(rings[i], j + 1),
                 pt(rings[i + 1], j + 1), pt(rings[i + 1], j), color, part)
    for r in (rings[0], rings[-1]):
        for j in range(8):
            tri((cx, r[0], cz), pt(r, j), pt(r, j + 1), color, part)

def ring(cx, cz, rings, color_fn, part=0, n=40):
    """Tapered cloth surface whose cells are colored by color_fn(i, j)."""
    def pt(r, j):
        y, rx, rz = r
        a = j * 2 * math.pi / n
        return (cx + math.sin(a) * rx, y, cz + math.cos(a) * rz)
    for i in range(len(rings) - 1):
        for j in range(n):
            quad(pt(rings[i], j), pt(rings[i], j + 1),
                 pt(rings[i + 1], j + 1), pt(rings[i + 1], j),
                 color_fn(i, j), part)
    for r, ci in ((rings[0], 0), (rings[-1], len(rings) - 2)):
        flip = ci == 0
        for j in range(n):
            a, b = pt(r, j), pt(r, j + 1)
            tri((cx, r[0], cz), b if flip else a, a if flip else b,
                color_fn(ci, j), part)

def decal(x, y, w, h, color, z):
    """Flat rectangular detail placed just in front of the face."""
    quad((x - w / 2, y - h / 2, z), (x + w / 2, y - h / 2, z),
         (x + w / 2, y + h / 2, z), (x - w / 2, y + h / 2, z), color)

def dot(x, y, r, color, z, n=8):
    points = [(x + r * math.cos(2 * math.pi * j / n),
               y + r * math.sin(2 * math.pi * j / n), z) for j in range(n)]
    for j in range(n):
        tri((x, y, z), points[j], points[(j + 1) % n], color)

# ------------------------------------------------------------ shared pieces --
def feet():
    """Flat sandals and short calves. Parts 1/2 swing during walking."""
    for side in (-1, 1):
        part = 1 if side < 0 else 2
        x = side * 0.17
        box(x, 0.035, 0.03, 0.24, 0.06, 0.36, LEATHER, part)
        box(x, 0.075, 0.13, 0.20, 0.03, 0.09, LEATHER, part)
        box(x, 0.075, -0.11, 0.20, 0.03, 0.07, LEATHER, part)
        box(x, 0.17, 0.00, 0.15, 0.20, 0.15, SKIN, part)

def arms(sleeve, short=True):
    """Relaxed A-pose arms. Parts 3/4 swing during walking."""
    for side in (-1, 1):
        part = 3 if side < 0 else 4
        x = side * 0.37
        if short:
            bevel(x, 0, [(1.26, 0.11, 0.12), (1.09, 0.10, 0.11)], sleeve, part)
            bevel(x, 0, [(1.11, 0.072, 0.08), (0.84, 0.075, 0.08)], SKIN, part)
        else:
            bevel(x, 0, [(1.24, 0.10, 0.11), (1.02, 0.09, 0.10),
                         (0.86, 0.075, 0.085)], sleeve, part)
            bevel(x, 0, [(0.88, 0.068, 0.072), (0.76, 0.065, 0.07)], SKIN, part)
        box(x, 0.75, 0.01, 0.13, 0.09, 0.13, SKIN, part)

def simple_face(z, brow=HAIR, smile=True):
    """Small, friendly pixel face: dot eyes, brows, nose and mouth."""
    for side in (-1, 1):
        x = side * 0.105
        dot(x, 1.77, 0.032, INK, z)
        dot(x + side * 0.008, 1.782, 0.011, WHITE, z + 0.002, 6)
        decal(x, 1.845, 0.105, 0.022, brow, z + 0.001)
    dot(0, 1.685, 0.022, SKIN_SHADE, z + 0.004, 6)
    if smile:
        decal(0, 1.585, 0.095, 0.018, INK, z + 0.002)

# -------------------------------------------------------------------- Bapak --
def batik_color(i, j):
    """Deterministic parang-like diagonal batik bands with small motifs."""
    d = (j + i * 2) % 14
    if d in (0, 1, 2):
        return BATIK_LITE
    if d in (7, 8):
        return BATIK_MID
    if (j - i) % 12 == 0 and i % 4 == 1:
        return BATIK_LITE
    return BATIK_BG

def bapak():
    faces.clear()
    feet()
    # Sarong: an A-line wrap with a subtle darker hem.
    ring(0, 0, [(0.25 + i * 0.028, 0.31 - i * 0.001, 0.25 - i * 0.001)
                for i in range(25)], batik_color, n=48)
    ring(0, 0, [(0.25, 0.312, 0.252), (0.29, 0.308, 0.249)],
         lambda i, j: BATIK_MID, n=16)
    # Loose sage t-shirt with a rounded belly and ribbed collar.
    bevel(0, 0.01, [(0.86, 0.29, 0.23), (0.94, 0.35, 0.28),
                    (1.12, 0.38, 0.30), (1.32, 0.34, 0.27),
                    (1.44, 0.25, 0.20)], GREEN)
    bevel(0, 0.01, [(1.42, 0.255, 0.21), (1.47, 0.23, 0.19)], GREEN_DARK)
    decal(0, 1.33, 0.22, 0.02, GREEN_LIGHT, 0.222)
    arms(GREEN, short=True)
    # Head with a slightly square, friendly silhouette.
    bevel(0, 0, [(1.49, 0.15, 0.13), (1.57, 0.21, 0.19),
                 (1.73, 0.25, 0.22), (1.94, 0.25, 0.22),
                 (2.04, 0.20, 0.17)], SKIN)
    for side in (-1, 1):
        box(side * 0.26, 1.73, 0.00, 0.07, 0.12, 0.10, SKIN)
        dot(side * 0.268, 1.73, 0.024, SKIN_SHADE, 0.056, 6)
        box(side * 0.235, 1.95, -0.02, 0.06, 0.12, 0.18, HAIR)
    simple_face(0.245)
    # Signature thick moustache and small smile beneath it.
    decal(0, 1.62, 0.28, 0.05, HAIR, 0.252)
    decal(-0.085, 1.635, 0.12, 0.03, HAIR, 0.254)
    decal(0.085, 1.635, 0.12, 0.03, HAIR, 0.254)
    # Peci: tapered black cap with a flat band and a small highlight.
    bevel(0, 0, [(2.02, 0.21, 0.18), (2.10, 0.255, 0.215),
                 (2.21, 0.245, 0.205), (2.26, 0.19, 0.16)], PECI)
    bevel(0, 0, [(2.07, 0.257, 0.217), (2.11, 0.255, 0.215)], PECI_LIGHT)
    decal(0, 2.14, 0.30, 0.025, PECI_LIGHT, 0.212)
    return list(faces)

# --------------------------------------------------------------------- Emak --
def floral_color(i, j):
    """Cream blossoms with warm centres scattered over a teal daster."""
    if j % 10 in (2, 3) and i % 7 in (2, 3):
        return FLOWER_CTR if (j % 10 == 2 and i % 7 == 3) else FLOWER
    if j % 10 == 7 and i % 9 == 4:
        return FLOWER
    return TEAL

def emak():
    faces.clear()
    feet()
    # Long, flared daster with an all-over floral print and darker hem.
    ring(0, 0, [(0.26 + i * 0.029, 0.30 - i * 0.002, 0.25 - i * 0.001)
                for i in range(28)], floral_color, n=48)
    ring(0, 0, [(0.26, 0.302, 0.252), (0.30, 0.298, 0.249)],
         lambda i, j: TEAL_DARK, n=16)
    # Bodice and long sleeves under the hijab drape.
    bevel(0, 0, [(1.02, 0.27, 0.22), (1.12, 0.30, 0.25),
                 (1.34, 0.29, 0.24), (1.48, 0.24, 0.20)], TEAL)
    arms(TEAL, short=False)
    # Cream apron with a neck strap, waist tie and front pocket.
    quad((-0.20, 1.20, 0.255), (0.20, 1.20, 0.255),
         (0.27, 0.74, 0.31), (-0.27, 0.74, 0.31), CREAM)
    quad((-0.15, 1.45, 0.20), (0.15, 1.45, 0.20),
         (0.17, 1.22, 0.255), (-0.17, 1.22, 0.255), CREAM_DARK)
    box(0, 1.18, 0.02, 0.56, 0.05, 0.44, CREAM)
    quad((-0.13, 0.99, 0.313), (0.13, 0.99, 0.313),
         (0.13, 0.79, 0.318), (-0.13, 0.79, 0.318), CREAM_DARK)
    decal(0, 0.89, 0.16, 0.02, CREAM, 0.320)
    # Head with a narrow chin and a wide, softly framed forehead.
    bevel(0, 0, [(1.51, 0.14, 0.13), (1.59, 0.20, 0.19),
                 (1.74, 0.24, 0.21), (1.94, 0.24, 0.21),
                 (2.03, 0.19, 0.17)], SKIN)
    for side in (-1, 1):
        box(side * 0.25, 1.74, 0.00, 0.065, 0.11, 0.09, SKIN)
    # Hijab: crown, side framing, and a drape falling over the chest.
    bevel(0, -0.02, [(1.96, 0.28, 0.25), (2.09, 0.30, 0.27),
                     (2.22, 0.27, 0.24), (2.28, 0.21, 0.18)], RUST)
    bevel(0, -0.07, [(1.26, 0.34, 0.28), (1.48, 0.33, 0.27),
                     (1.72, 0.29, 0.25)], RUST)
    for side in (-1, 1):
        quad((side * 0.245, 1.97, 0.00), (side * 0.30, 1.97, -0.04),
             (side * 0.30, 1.46, -0.02), (side * 0.245, 1.50, 0.16), RUST_DARK)
        quad((side * 0.245, 1.50, 0.16), (side * 0.30, 1.46, 0.12),
             (side * 0.23, 1.39, 0.20), (side * 0.21, 1.45, 0.22), RUST_LIGHT)
    quad((-0.26, 1.99, 0.05), (-0.13, 1.93, 0.225),
         (0.13, 1.93, 0.225), (0.26, 1.99, 0.05), RUST_LIGHT)
    simple_face(0.225, brow=INK)
    # A soft, closed-mouth smile suited to the character reference.
    decal(0, 1.565, 0.10, 0.018, INK, 0.227)
    return list(faces)

# ------------------------------------------------------------------- export --
# Pixel texture atlas: deliberate clusters and painted folds, no random noise.
from PIL import Image, ImageDraw
import io
palette=[]
models=[('bapak',bapak()),('emak',emak())]
for _,fs in models:
    for f in fs:
        if f[3] not in palette: palette.append(f[3])
TILE=32; W=256; H=((len(palette)+7)//8)*TILE
atlas=Image.new('RGB',(W,H))
for idx,col in enumerate(palette):
    base=tuple(round(c*255) for c in col)
    tile=Image.new('RGB',(32,32),base); d=ImageDraw.Draw(tile)
    shade=lambda factor: tuple(max(0,min(255,round(c*factor))) for c in base)
    fabric=col in [GREEN,GREEN_DARK,GREEN_LIGHT,TEAL,TEAL_DARK,RUST,RUST_DARK,RUST_LIGHT,CREAM,CREAM_DARK]
    if fabric:
        # Four tone cloth palette, larger angular shadow clusters at folds.
        d.polygon([(0,0),(4,0),(4,8),(7,8),(7,17),(4,17),(4,27),(0,31)],fill=shade(.67))
        d.polygon([(28,0),(31,0),(31,31),(26,31),(26,23),(28,23),(28,10),(25,10),(25,7),(28,7)],fill=shade(.73))
        d.polygon([(9,4),(12,4),(12,12),(10,12),(10,22),(8,22),(8,15),(9,15)],fill=shade(1.16))
        d.polygon([(20,12),(22,12),(22,27),(19,27),(19,24),(20,24)],fill=shade(.83))
        d.rectangle((0,29,31,31),fill=shade(.66))
        d.line((3,28,28,28),fill=shade(1.13))
        for x in range(5,28,4):d.point((x,30),fill=shade(1.02))
    elif col in [PECI,PECI_LIGHT,HAIR,LEATHER]:
        d.rectangle((0,0,5,31),fill=shade(.75));d.rectangle((6,2,24,3),fill=shade(1.25));d.rectangle((0,28,31,31),fill=shade(.70))
    elif col==SKIN:
        d.rectangle((0,0,2,31),fill=shade(.90));d.rectangle((29,0,31,31),fill=shade(.88))
    atlas.paste(tile,((idx%8)*32,(idx//8)*32))
atlas_dir=ROOT/'assets/characters/textures';atlas_dir.mkdir(parents=True,exist_ok=True)
atlas.save(atlas_dir/'character-pixel-atlas.png')
mem=io.BytesIO();atlas.save(mem,format='PNG');png=mem.getvalue()
def uvs(f,fs):
    col=f[3]; idx=palette.index(col)
    a,b,c=f[:3];ab=[b[i]-a[i] for i in range(3)];ac=[c[i]-a[i] for i in range(3)]
    normal=[ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0]]
    axis=max(range(3),key=lambda i:abs(normal[i]));axes=(0,1) if axis==2 else ((2,1) if axis==0 else (0,2))
    pts=[p for face in fs if face[3]==col for p in face[:3]]
    bounds=[(min(p[i] for p in pts),max(p[i] for p in pts)) for i in axes]
    result=[]
    for p in f[:3]:
        xy=[(p[i]-lo)/(hi-lo) if hi-lo>1e-6 else .5 for i,(lo,hi) in zip(axes,bounds)]
        result.append(((idx%8*32+.5+xy[0]*31)/W,(idx//8*32+.5+(1-xy[1])*31)/H))
    return result

def glb(name,fs,uv):
    pos=[p for f in fs for p in f[:3]];flat_uv=[p for tri in uv for p in tri]
    pbytes=b''.join(struct.pack('<3f',*p) for p in pos);ubytes=b''.join(struct.pack('<2f',*p) for p in flat_uv)
    data=pbytes+ubytes+png;data+=b'\0'*(-len(data)%4)
    doc={'asset':{'version':'2.0','generator':'WARVA UV pixel texture pipeline'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':name,'mesh':0}],'meshes':[{'primitives':[{'attributes':{'POSITION':0,'TEXCOORD_0':1},'material':0}]}],'materials':[{'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1},'doubleSided':True}],'textures':[{'sampler':0,'source':0}],'samplers':[{'magFilter':9728,'minFilter':9728,'wrapS':33071,'wrapT':33071}],'images':[{'bufferView':2,'mimeType':'image/png'}],'buffers':[{'byteLength':len(data)}],'bufferViews':[{'buffer':0,'byteOffset':0,'byteLength':len(pbytes)},{'buffer':0,'byteOffset':len(pbytes),'byteLength':len(ubytes)},{'buffer':0,'byteOffset':len(pbytes)+len(ubytes),'byteLength':len(png)}],'accessors':[{'bufferView':0,'componentType':5126,'count':len(pos),'type':'VEC3','min':[min(p[i] for p in pos) for i in range(3)],'max':[max(p[i] for p in pos) for i in range(3)]},{'bufferView':1,'componentType':5126,'count':len(pos),'type':'VEC2'}]}
    js=json.dumps(doc,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
    (ROOT/'assets/characters/models'/f'{name}.glb').write_bytes(struct.pack('<III',0x46546c67,2,28+len(js)+len(data))+struct.pack('<II',len(js),0x4e4f534a)+js+struct.pack('<II',len(data),0x004e4942)+data)
header=['// Generated by tools/build_characters.py\n#pragma once\nnamespace warva {\nstruct ModelFace { float p[9]; float color[3]; int part; float uv[6]; };']
header.append(f'inline constexpr int characterAtlasWidth={W}, characterAtlasHeight={H};')
header.append('inline constexpr unsigned char characterAtlasPixels[]={'+','.join(map(str,atlas.tobytes()))+'};')
for name,fs in models:
    uv=[uvs(f,fs) for f in fs];glb(name,fs,uv)
    header.append(f'inline constexpr ModelFace {name}Model[]={{')
    nums=lambda xs:','.join(f'{v:.6f}f' for v in xs)
    for f,coords in zip(fs,uv):header.append('{{'+nums([v for p in f[:3] for v in p])+'},{'+nums(f[3])+'},'+str(f[4])+',{'+nums([v for p in coords for v in p])+'}},')
    header.append('};');print(name,len(fs),'triangles, embedded nearest-filtered UV atlas')
header.append('}')
(ROOT/'src/CharacterModels.h').write_text('\n'.join(header)+'\n')
