#!/usr/bin/env python3
"""WARVA NPC Wave 3 (cumulative). Run from WARVA root with --install. Pillow required.
Standalone NPC assets, preserving the V2.3 main cast. No network required.
"""
import argparse, io, json, math, struct, tempfile
from pathlib import Path
from PIL import Image, ImageDraw

T=16; TILES={}; FACES=[]

def tile(name, base, paint=None):
    im=Image.new('RGB',(T,T),base)
    if paint: paint(ImageDraw.Draw(im))
    TILES[name]=im
    return name

def rect(d,coords,c): d.rectangle(coords,fill=c)

def cloth(name, base, shadow, deep, light, trim=None):
    def paint(d):
        rect(d,(0,0,2,15),shadow); rect(d,(0,10,1,15),deep)
        rect(d,(13,0,15,15),shadow); rect(d,(14,7,15,15),deep)
        rect(d,(3,1,6,3),light); rect(d,(4,4,5,6),light)
        rect(d,(10,6,12,10),shadow); rect(d,(9,10,11,13),shadow)
        rect(d,(0,14,15,15),deep)
        if trim: rect(d,(0,13,15,13),trim)
    return tile(name,base,paint)

cloth('skin','#e5ae77','#bf7d51','#945235','#ffd6a0')
cloth('skin_dark','#bf885c','#a66a48','#794630','#e6af78')
cloth('hair','#47332d','#332523','#211b1d','#745148')
cloth('hair_black','#332d31','#242127','#19171d','#554951')
cloth('sole','#373038','#29262e','#211e25','#68606a')
cloth('shoe','#69513c','#493a30','#352b27','#a1855e')
cloth('sneaker','#e6d8bc','#b8b4a4','#777d80','#fff0ce','#656c70')
cloth('denim','#546578','#3b485e','#293247','#7b8ba0')
cloth('black_jeans','#45444a','#30313a','#22232c','#6c6970')
cloth('park_shirt','#4e6851','#364b3c','#26372c','#789075')
cloth('cap','#46594e','#303e37','#242e29','#798f74')
cloth('orange','#d57532','#a94c2a','#793420','#f5a353')
cloth('tote','#c7ae83','#9b815c','#6e5b48','#f0d6a0')
cloth('tee','#e3d3ac','#bba681','#8e7c65','#fae9c2')
cloth('outer','#555055','#38363e','#26262e','#80737c')
cloth('shroud','#e1deca','#bcb9af','#828998','#fcf4dd')
cloth('shroud_shadow','#b2b2ac','#90949b','#6f7481','#e1dfd0')
cloth('shroud_edge','#d4cbbb','#a39e98','#797d89','#fff4d9')
tile('face_shadow','#4d4d4b'); tile('silver','#e5e7d0'); tile('whistle','#d7b259')

def human_face(name,base,shadow,highlight,moustache=False):
    def paint(d):
        rect(d,(0,0,15,1),shadow);rect(d,(0,1,1,14),shadow);rect(d,(14,1,15,14),shadow)
        rect(d,(3,1,12,2),highlight);rect(d,(0,13,15,15),shadow)
        for x in (3,10):
            rect(d,(x,4,x+3,4),'#49302a');rect(d,(x,6,x+3,6),'#332527')
            rect(d,(x,7,x+3,8),'#f7e9c7');rect(d,(x+1,7,x+2,9),'#543a2c')
            rect(d,(x+1,7,x+1,8),'#302325');rect(d,(x+2,7,x+2,7),'#fff5d9')
        rect(d,(7,9,8,10),shadow);rect(d,(7,9,7,9),highlight)
        if moustache:
            rect(d,(5,11,10,11),'#46302b');rect(d,(4,12,6,12),'#46302b');rect(d,(9,12,11,12),'#46302b')
        else:
            rect(d,(6,12,9,12),'#865144');rect(d,(7,13,8,13),highlight)
    tile(name,base,paint)
human_face('park_face','#c59061','#a66a48','#e6af78',True)
human_face('skena_face','#e5ae77','#bf7d51','#ffd6a0')

def vest(d):
    rect(d,(0,0,2,15),'#a94c2a');rect(d,(13,0,15,15),'#a94c2a')
    rect(d,(3,0,4,15),'#e7dfae');rect(d,(11,0,12,15),'#e7dfae')
    rect(d,(0,9,15,10),'#f4e8b7');rect(d,(7,0,8,15),'#693d30')
    rect(d,(5,2,6,4),'#f5a353');rect(d,(9,11,10,13),'#a94c2a')
    rect(d,(0,14,15,15),'#793420')
tile('vest','#d57532',vest)

def vest_back(d):
    vest(d);rect(d,(5,0,10,8),'#d57532');rect(d,(5,3,10,5),'#f5a353')
    rect(d,(0,9,15,10),'#f4e8b7')
tile('vest_back','#d57532',vest_back)

def outer_front(d):
    rect(d,(0,0,4,15),'#38363e');rect(d,(11,0,15,15),'#38363e');rect(d,(5,0,10,15),'#e3d3ac')
    rect(d,(5,0,10,2),'#bba681');rect(d,(1,2,3,5),'#80737c');rect(d,(12,2,13,5),'#80737c')
    rect(d,(7,5,8,7),'#a04e41');rect(d,(6,6,9,6),'#a04e41');rect(d,(0,14,4,15),'#26262e');rect(d,(11,14,15,15),'#26262e')
    rect(d,(5,13,10,15),'#bba681')
tile('outer_front','#555055',outer_front)

def tote_front(d):
    rect(d,(0,0,1,15),'#9b815c');rect(d,(14,0,15,15),'#9b815c');rect(d,(0,13,15,15),'#6e5b48')
    rect(d,(4,4,11,11),'#4c6b61');rect(d,(5,5,10,10),'#e6d0a6');rect(d,(6,6,9,9),'#a25b43')
    rect(d,(7,5,8,10),'#a25b43')
tile('tote_front','#c7ae83',tote_front)

def ghost_face(d):
    rect(d,(0,0,15,2),'#828987');rect(d,(0,0,1,15),'#92958c');rect(d,(14,0,15,15),'#92958c')
    rect(d,(0,13,15,15),'#959990')
    for x in (3,10):
        rect(d,(x,5,x+3,9),'#5a5e5e');rect(d,(x+1,6,x+2,8),'#34353c');rect(d,(x+2,6,x+2,6),'#c0c9b9')
    rect(d,(7,10,8,11),'#979b91');rect(d,(6,12,9,12),'#6e726e');rect(d,(7,13,8,13),'#525657')
tile('ghost_face','#c9c8b6',ghost_face)

def wrap(d):
    for y in (2,7,12):
        rect(d,(0,y,7,y),'#bcb9af');rect(d,(7,y+1,15,y+1),'#bcb9af');rect(d,(3,y-1,11,y-1),'#fcf4dd')
    rect(d,(0,0,1,15),'#828998');rect(d,(14,0,15,15),'#bcb9af')
    rect(d,(0,14,15,15),'#a3a5a7')
tile('wrap','#e1deca',wrap)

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


def shoes_and_legs(pants,shoe):
    for s in (-1,1):
        p=1 if s<0 else 2;x=s*.17
        box(x-.12,.13,-.13,x+.12,.79,.14,pants,p)
        box(x-.14,0,-.13,x+.14,.055,.25,'sole',p)
        box(x-.135,.055,-.12,x+.135,.18,.24,shoe,p)

def human_head(face,skin,hair,cap=False):
    box(-.30,1.50,-.25,.30,1.60,.27,skin)
    box(-.37,1.60,-.29,.37,2.11,.29,skin,front=face)
    for s in (-1,1):
        x=s*.39;box(x-.055,1.72,-.10,x+.055,1.89,.11,skin)
    box(-.38,1.87,-.315,.38,2.14,-.25,hair)
    box(-.38,2.06,-.30,.38,2.17,.30,hair)
    if cap:
        box(-.40,2.09,-.32,.40,2.23,.32,'cap')
        box(-.34,2.23,-.26,.34,2.28,.26,'cap')
        box(-.39,2.08,.30,.39,2.13,.53,'cap')
    else:
        # Asymmetrical, stepped curtain fringe, not a helmet-like uniform block.
        box(-.38,2.10,-.32,.05,2.26,.32,hair)
        box(.07,2.11,-.30,.34,2.23,.30,hair)
        box(-.37,1.98,.287,-.20,2.13,.35,hair)
        box(-.30,2.03,.29,-.09,2.17,.36,hair)
        box(.09,2.01,.29,.34,2.15,.35,hair)
        box(.25,1.92,-.13,.39,2.08,.26,hair)
        box(-.39,1.91,-.24,-.30,2.07,.22,hair)
        box(-.27,1.78,-.32,.27,1.91,-.23,hair)

def human_arms(sleeve,skin,long=False):
    for s in (-1,1):
        p=3 if s<0 else 4;x=s*.36
        box(x-.12,.99,-.13,x+.12,1.38,.13,sleeve,p)
        box(x-.095,.76,-.10,x+.095,1.01,.115,sleeve if long else skin,p)
        box(x-.105,.64,-.105,x+.105,.79,.14,skin,p)

def tukang_parkir():
    FACES.clear();shoes_and_legs('denim','shoe')
    box(-.29,.72,-.20,.29,1.42,.22,'park_shirt')
    box(-.31,.77,-.225,.31,1.38,.245,'orange',front='vest',back='vest_back')
    box(-.13,1.41,-.12,.13,1.54,.13,'skin_dark')
    human_arms('park_shirt','skin_dark')
    human_head('park_face','skin_dark','hair',True)
    box(-.015,1.25,.248,.015,1.42,.265,'sole')
    box(-.045,1.18,.25,.045,1.27,.31,'whistle')
    # Ticket booklet held in left hand; moves with arm.
    box(-.44,.65,.14,-.27,.80,.19,'tote',3,front='silver')
    return list(FACES)

def anak_skena():
    FACES.clear();shoes_and_legs('black_jeans','sneaker')
    box(-.32,.71,-.21,.32,1.40,.23,'outer',front='outer_front')
    box(-.13,1.39,-.12,.13,1.55,.12,'skin')
    human_arms('outer','skin',True)
    human_head('skena_face','skin','hair_black')
    # Canvas tote with visible shoulder straps, on one side of the body.
    box(.23,.59,-.17,.45,1.03,.16,'tote',front='tote_front')
    box(.26,1.02,.15,.30,1.42,.19,'tote')
    box(.33,1.02,-.19,.37,1.42,-.15,'tote')
    box(.26,1.39,-.18,.37,1.43,.17,'tote')
    return list(FACES)

def pocong():
    FACES.clear()
    # Hard-edge stacked shroud. No limbs, no rounded primitives.
    box(-.13,.02,-.11,.13,.14,.12,'shroud_shadow')
    box(-.21,.14,-.17,.21,.34,.18,'shroud_edge')
    box(-.27,.34,-.23,.27,.75,.23,'wrap')
    box(-.32,.75,-.27,.32,1.28,.27,'wrap')
    box(-.25,1.28,-.22,.25,1.52,.23,'shroud')
    # Fabric wraps the face on all sides, a recessed opening.
    box(-.40,1.49,-.33,.40,2.10,.30,'shroud')
    box(-.25,1.62,.299,.25,2.00,.31,'face_shadow',front='ghost_face')
    box(-.40,1.49,.30,-.29,2.10,.36,'shroud_edge')
    box(.29,1.49,.30,.40,2.10,.36,'shroud_edge')
    box(-.29,2.00,.30,.29,2.10,.36,'shroud_edge')
    box(-.29,1.49,.30,.29,1.61,.36,'shroud_shadow')
    box(-.31,2.10,-.27,.31,2.22,.27,'shroud')
    box(-.15,2.22,-.12,.15,2.32,.12,'shroud_edge')
    box(-.09,2.32,-.10,.09,2.43,.10,'shroud')
    box(-.21,2.26,-.07,-.09,2.40,.07,'shroud_shadow')
    box(.09,2.26,-.07,.21,2.38,.07,'shroud')
    box(-.10,.10,.12,.10,.20,.17,'shroud_edge')
    return list(FACES)

# Wave 2: new silhouettes and individually painted chunky UV surfaces.
cloth('motor_black','#44454e','#292e38','#1f222a','#6b6c76')
cloth('motor_red','#a84b3a','#77352f','#4b292b','#d67b50')
cloth('helmet','#b64a35','#7f352d','#44282b','#df8051')
cloth('visor','#344c5e','#243441','#19242e','#7c9b9f')
cloth('glove','#39383d','#28282e','#202027','#69636b')
cloth('purple','#8d6689','#67465f','#493447','#b990a4')
cloth('hijab_blue','#527e8b','#375966','#293d4b','#8eb3b4')
cloth('hijab_edge','#416575','#304e5e','#273d49','#71949d')
cloth('maroon','#98545e','#703c49','#4a3039','#cb8490')
cloth('market_bag','#b78b61','#906349','#654a39','#e0b889')
cloth('ghost_hair','#39323b','#28252c','#18171e','#68565e')
cloth('ghost_dress','#dedbd1','#a6a6aa','#797e89','#f9f3e3')
cloth('ghost_skin','#d2d0bd','#a4a79d','#787b79','#f5e9d2')
human_face('motor_face','#c59061','#a66a48','#e6af78')
human_face('ibu_daster_face','#d4a174','#b37759','#f5c894')
human_face('ibu_hijab_face','#e5ae77','#bf7d51','#ffd6a0')

def motor_jacket(d):
    rect(d,(0,0,2,15),'#292e38');rect(d,(13,0,15,15),'#292e38')
    rect(d,(0,2,5,4),'#a84b3a');rect(d,(10,2,15,4),'#a84b3a')
    rect(d,(1,2,4,2),'#d67b50');rect(d,(11,2,14,2),'#d67b50')
    rect(d,(7,0,8,15),'#24272f');rect(d,(7,2,7,11),'#a6aaa6')
    rect(d,(2,8,5,9),'#6b6c76');rect(d,(10,8,13,9),'#6b6c76')
    rect(d,(0,14,15,15),'#1f222a')
tile('motor_jacket','#44454e',motor_jacket)

def helmet_front(d):
    rect(d,(0,0,15,2),'#df8051');rect(d,(0,3,15,11),'#44282b')
    rect(d,(1,4,14,10),'#344c5e');rect(d,(2,4,10,5),'#7c9b9f')
    rect(d,(0,12,15,15),'#7f352d');rect(d,(5,13,10,13),'#df8051')
tile('helmet_front','#b64a35',helmet_front)

def flower_pattern(name,base,shadow,highlight,petal,center):
    def paint(d):
        rect(d,(0,0,2,15),shadow);rect(d,(14,0,15,15),shadow)
        rect(d,(4,0,5,4),highlight);rect(d,(10,9,11,14),shadow)
        for x,y in [(5,5),(11,2),(10,10),(3,12)]:
            rect(d,(x-1,y,x+1,y),petal);rect(d,(x,y-1,x,y+1),petal)
            rect(d,(x,y,x,y),center)
        rect(d,(0,15,15,15),shadow)
    tile(name,base,paint)
flower_pattern('daster_flower','#98545e','#703c49','#cb8490','#f2c6a6','#dfaa5c')
flower_pattern('hijab_tunic','#8d6689','#67465f','#b990a4','#e8d2c0','#d8ac66')

def basket(d):
    for y in range(1,16,3):
        rect(d,(0,y,15,y),'#906349')
        for x in range((y%2)*2,16,4):rect(d,(x,y+1,min(x+1,15),min(y+2,15)),'#e0b889')
    rect(d,(0,14,15,15),'#654a39')
tile('basket','#b78b61',basket)

def kunti_face(d):
    rect(d,(0,0,15,2),'#a4a79d');rect(d,(0,0,2,15),'#a4a79d');rect(d,(13,0,15,15),'#a4a79d')
    for x in (3,10):
        rect(d,(x,5,x+3,9),'#777a78');rect(d,(x,6,x+3,8),'#302b33')
        rect(d,(x+1,7,x+2,7),'#a65357');rect(d,(x+1,6,x+1,6),'#e6c2a9')
    rect(d,(7,9,8,11),'#a4a79d');rect(d,(6,12,9,12),'#62525b');rect(d,(0,14,15,15),'#a4a79d')
tile('kunti_face','#d2d0bd',kunti_face)

def anak_motor():
    FACES.clear();shoes_and_legs('denim','shoe')
    box(-.32,.72,-.22,.32,1.42,.24,'motor_black',front='motor_jacket')
    box(-.15,1.40,-.14,.15,1.52,.15,'motor_red')
    human_arms('motor_black','skin_dark',True)
    for s in (-1,1):
        x=s*.36;p=3 if s<0 else 4
        box(x-.12,1.22,-.14,x+.12,1.34,.14,'motor_red',p)
        box(x-.107,.65,-.11,x+.107,.78,.15,'glove',p)
    human_head('motor_face','skin_dark','hair_black')
    # helmet carried at hip, not on head; stepped outline and broad visor
    box(.30,.58,.13,.66,.89,.48,'helmet',4,front='helmet_front')
    box(.35,.89,.18,.61,.96,.43,'helmet',4)
    box(.36,.52,.18,.60,.58,.43,'helmet',4)
    return list(FACES)

def sandals():
    for s in (-1,1):
        p=1 if s<0 else 2;x=s*.16
        box(x-.105,.10,-.105,x+.105,.73,.105,'skin',p)
        box(x-.13,0,-.12,x+.13,.055,.23,'sole',p)
        box(x-.12,.055,-.11,x+.12,.125,.22,'skin',p)
        box(x-.13,.10,.05,x+.13,.15,.16,'shoe',p)

def ibu_daster():
    FACES.clear();sandals()
    box(-.34,.55,-.23,.34,1.00,.25,'daster_flower')
    box(-.29,.98,-.20,.29,1.41,.23,'daster_flower')
    box(-.36,.51,-.25,.36,.60,.27,'maroon')
    human_arms('maroon','skin')
    box(-.13,1.40,-.12,.13,1.54,.13,'skin')
    box(-.30,1.50,-.25,.30,1.60,.27,'skin')
    box(-.37,1.60,-.29,.37,2.11,.29,'skin',front='ibu_daster_face')
    for side in (-1,1):
        x=side*.39;box(x-.055,1.72,-.10,x+.055,1.89,.11,'skin')
    box(-.38,1.82,-.32,.38,2.15,-.24,'hair_black')
    box(-.38,2.06,-.31,.38,2.17,.30,'hair_black')
    # Side-parted swept fringe and tucked sides; distinct from the skena cut.
    box(-.37,1.99,.29,.10,2.10,.34,'hair_black')
    box(-.37,1.91,.29,-.18,2.00,.34,'hair_black')
    box(.29,1.85,-.21,.39,2.10,.26,'hair_black')
    box(-.39,1.82,-.23,-.30,2.10,.21,'hair_black')
    # Hair tied in a low bun, distinctly different from the skena fringe.
    box(-.23,1.72,-.44,.23,2.02,-.28,'hair_black')
    box(-.15,1.78,-.49,.15,1.96,-.43,'hair_black')
    box(-.30,2.13,-.30,.30,2.24,.30,'hair_black')
    for s in (-1,1):
        x=s*.397;box(x-.04,1.72,.09,x+.04,1.79,.15,'whistle')
    # woven market basket in right hand
    box(.31,.48,.09,.62,.80,.35,'basket',4)
    box(.32,.79,.08,.61,.84,.36,'market_bag',4)
    box(.36,.84,.14,.41,.97,.19,'market_bag',4)
    box(.54,.84,.14,.59,.97,.19,'market_bag',4)
    box(.36,.94,.14,.59,.99,.19,'market_bag',4)
    return list(FACES)

def ibu_hijab():
    FACES.clear();shoes_and_legs('black_jeans','shoe')
    box(-.32,.56,-.22,.32,1.02,.25,'hijab_tunic')
    box(-.29,1.00,-.19,.29,1.41,.23,'hijab_tunic')
    human_arms('purple','skin',True)
    # Stepped hood and shoulder drape, with face recessed into the hood.
    box(-.39,1.50,-.32,.39,2.16,.29,'hijab_blue')
    box(-.34,2.16,-.27,.34,2.26,.26,'hijab_blue')
    box(-.28,1.65,.29,.28,2.04,.31,'skin',front='ibu_hijab_face')
    box(-.39,1.50,.29,-.28,2.12,.36,'hijab_edge')
    box(.28,1.50,.29,.39,2.12,.36,'hijab_edge')
    box(-.28,2.04,.30,.28,2.16,.36,'hijab_blue')
    box(-.34,1.39,.20,.34,1.65,.35,'hijab_blue')
    box(-.22,1.23,.25,.22,1.39,.35,'hijab_edge')
    box(.24,1.37,.35,.31,1.44,.39,'whistle')
    return list(FACES)

def kuntilanak():
    FACES.clear()
    # Floating dress with hard-edged, staggered hem; no visible feet.
    box(-.28,.10,-.22,.28,.31,.23,'ghost_dress')
    box(-.36,.31,-.25,.36,.58,.26,'ghost_dress')
    box(-.29,.58,-.22,.29,.99,.23,'ghost_dress')
    box(-.24,.99,-.19,.24,1.44,.20,'ghost_dress')
    box(-.31,.08,-.14,-.18,.23,.14,'ghost_dress')
    box(.16,.08,-.17,.29,.25,.12,'ghost_dress')
    for s in (-1,1):
        x=s*.33
        box(x-.10,1.02,-.115,x+.10,1.38,.12,'ghost_dress')
        box(x-.075,.71,-.09,x+.075,1.04,.09,'ghost_skin')
        box(x-.09,.64,-.10,x+.09,.77,.12,'ghost_skin')
    box(-.13,1.42,-.12,.13,1.57,.13,'ghost_skin')
    box(-.33,1.57,-.26,.33,2.10,.29,'ghost_skin',front='kunti_face')
    box(-.36,2.07,-.31,.36,2.21,.32,'ghost_hair')
    box(-.40,1.11,-.37,.40,2.08,-.24,'ghost_hair')
    box(-.36,.84,-.36,.31,1.13,-.24,'ghost_hair')
    box(-.40,1.13,-.25,-.25,2.12,.32,'ghost_hair')
    box(.25,1.26,-.25,.40,2.12,.32,'ghost_hair')
    box(-.29,1.91,.29,-.04,2.10,.34,'ghost_hair')
    box(-.30,1.72,.29,-.17,1.92,.34,'ghost_hair')
    box(.14,1.98,.29,.31,2.10,.34,'ghost_hair')
    return list(FACES)

# Wave 3: additional Indonesian everyday customers; preserve all prior tiles.
cloth('youth_red','#b85843','#863b32','#552b2a','#ed9870')
cloth('shorts','#887d66','#645b50','#423e38','#b1a38a')
cloth('hoodie','#627f98','#425e77','#2c4157','#9fb7c9')
cloth('backpack','#ac8651','#80603c','#5a4330','#d9b576')
cloth('ojol_green','#46894e','#2d633e','#21462f','#86c66b')
cloth('ojol_dark','#364543','#293337','#1e272b','#677972')
cloth('singlet','#e0d9bb','#b3ad98','#827e73','#fff3d3')
cloth('neighbour_shorts','#7b8060','#575c45','#3c4335','#a9ab81')
cloth('office_batik','#596d83','#3d5067','#2b394c','#8296aa')
cloth('office_pants','#55525b','#3b3945','#282833','#85808b')
cloth('work_bag','#695046','#49382f','#33282a','#9d7c62')
cloth('delivery_bag','#4d754b','#375a3d','#253e2e','#89a96b')
tile('glasses','#393640');tile('badge','#e7dec4');tile('lanyard','#aa6244')
human_face('youth_face','#d49b68','#b5794f','#f5c894')
human_face('student_face','#e5ae77','#bf7d51','#ffd6a0')
human_face('ojol_face','#bc865b','#925d40','#e2a775')
human_face('neighbour_face','#cd9769','#a56b4a','#edb887',True)
human_face('office_face','#dca877','#b67d57','#f4c996')

def youth_print(d):
    rect(d,(0,0,2,15),'#863b32');rect(d,(13,0,15,15),'#863b32');rect(d,(0,14,15,15),'#552b2a')
    rect(d,(5,0,10,1),'#552b2a');rect(d,(4,3,11,10),'#e7c591');rect(d,(5,4,10,9),'#4d726d')
    rect(d,(6,5,9,7),'#e7c591');rect(d,(7,4,8,8),'#e7c591');rect(d,(4,11,11,11),'#ed9870')
tile('youth_print','#b85843',youth_print)

def hoodie_front(d):
    rect(d,(0,0,2,15),'#425e77');rect(d,(13,0,15,15),'#425e77');rect(d,(4,0,11,2),'#2c4157')
    rect(d,(5,2,5,6),'#d0cbb3');rect(d,(10,2,10,7),'#d0cbb3');rect(d,(3,10,12,13),'#425e77')
    rect(d,(4,10,5,10),'#9fb7c9');rect(d,(10,10,11,10),'#9fb7c9');rect(d,(0,14,15,15),'#2c4157')
tile('hoodie_front','#627f98',hoodie_front)

def ojol_front(d):
    rect(d,(0,0,2,15),'#293337');rect(d,(13,0,15,15),'#293337');rect(d,(0,3,15,5),'#364543')
    rect(d,(1,4,6,4),'#c6d7b0');rect(d,(9,4,14,4),'#c6d7b0');rect(d,(7,0,8,15),'#21462f')
    rect(d,(7,1,7,12),'#b7c5a4');rect(d,(2,10,5,11),'#2d633e');rect(d,(10,10,13,11),'#2d633e')
    rect(d,(0,14,15,15),'#21462f')
tile('ojol_front','#46894e',ojol_front)

def singlet_front(d):
    rect(d,(0,0,2,15),'#b3ad98');rect(d,(13,0,15,15),'#b3ad98');rect(d,(4,0,11,1),'#827e73')
    rect(d,(3,5,7,6),'#fff3d3');rect(d,(3,7,5,8),'#fff3d3');rect(d,(9,10,12,11),'#b3ad98')
    rect(d,(0,14,15,15),'#827e73')
tile('singlet_front','#e0d9bb',singlet_front)

def batik_front(d):
    rect(d,(0,0,1,15),'#3d5067');rect(d,(14,0,15,15),'#3d5067')
    for y in (2,7,12):
        for x in (3,10):
            rect(d,(x,y,x+2,y),'#d8b37d');rect(d,(x+1,y-1,x+1,y+1),'#d8b37d');rect(d,(x+1,y,x+1,y),'#8296aa')
    rect(d,(7,0,8,15),'#2b394c');rect(d,(7,4,7,4),'#d8b37d');rect(d,(7,10,7,10),'#d8b37d')
    rect(d,(0,14,15,15),'#3d5067')
tile('batik_front','#596d83',batik_front)

def short_legs(pants,skin,footwear):
    for side in (-1,1):
        p=1 if side<0 else 2;x=side*.17
        box(x-.125,.40,-.13,x+.125,.79,.14,pants,p)
        box(x-.095,.13,-.105,x+.095,.41,.115,skin,p)
        box(x-.14,0,-.13,x+.14,.055,.25,'sole',p)
        box(x-.135,.055,-.12,x+.135,.18,.24,footwear,p)

def cropped_head(face,skin,hair,style='crop'):
    box(-.30,1.50,-.25,.30,1.60,.27,skin)
    box(-.37,1.60,-.29,.37,2.11,.29,skin,front=face)
    for side in (-1,1):
        x=side*.39;box(x-.055,1.72,-.10,x+.055,1.89,.11,skin)
    box(-.38,1.89,-.32,.38,2.13,-.25,hair)
    box(-.38,2.06,-.30,.38,2.16,.30,hair)
    if style=='bald':
        box(-.38,1.91,-.30,-.30,2.07,.11,hair);box(.30,1.91,-.30,.38,2.07,.11,hair)
        # Exposed crown with a receding hairline.
        box(-.27,2.155,-.20,.27,2.19,.26,skin)
    elif style=='side':
        box(-.35,2.12,-.30,.25,2.24,.31,hair);box(-.35,1.98,.285,-.10,2.13,.35,hair)
        box(-.10,2.03,.29,.19,2.13,.35,hair);box(.29,1.89,-.22,.39,2.10,.18,hair)
    else:
        box(-.32,2.12,-.25,.32,2.22,.26,hair);box(-.23,2.22,-.19,.13,2.28,.18,hair)
        box(-.29,2.00,.29,-.12,2.11,.34,hair);box(.10,2.02,.29,.29,2.11,.34,hair)

def glasses():
    # Thin voxel frames, open centres so painted eyes remain visible.
    for side in (-1,1):
        x=side*.16
        for y in (1.925,1.795):box(x-.12,y,.292,x+.12,y+.023,.324,'glasses')
        for xx in (x-.12,x+.097):box(xx,1.817,.292,xx+.023,1.925,.324,'glasses')
    box(-.04,1.88,.293,.04,1.91,.323,'glasses')

def anak_muda():
    FACES.clear();short_legs('shorts','skin','sneaker')
    box(-.30,.72,-.20,.30,1.42,.23,'youth_red',front='youth_print')
    box(-.13,1.40,-.12,.13,1.54,.13,'skin');human_arms('youth_red','skin');cropped_head('youth_face','skin','hair_black')
    return list(FACES)

def mahasiswa():
    FACES.clear();shoes_and_legs('denim','sneaker')
    box(-.31,.72,-.22,.31,1.42,.24,'hoodie',front='hoodie_front')
    box(-.22,1.34,-.33,.22,1.55,-.15,'hoodie');human_arms('hoodie','skin',True)
    box(-.13,1.41,-.12,.13,1.54,.13,'skin');cropped_head('student_face','skin','hair','side');glasses()
    box(-.27,.83,-.43,.27,1.40,-.22,'backpack');box(-.22,.88,-.49,.22,1.14,-.43,'work_bag')
    for x in (-.22,.17):box(x,1.07,.24,x+.05,1.43,.28,'backpack');box(x,1.40,-.29,x+.05,1.45,.24,'backpack')
    return list(FACES)

def ojol():
    FACES.clear();shoes_and_legs('black_jeans','shoe')
    box(-.31,.72,-.22,.31,1.42,.24,'ojol_green',front='ojol_front');human_arms('ojol_dark','skin_dark',True)
    box(-.13,1.41,-.12,.13,1.54,.13,'skin_dark')
    # Generic green helmet worn open, distinct from the carried red helmet.
    box(-.36,1.60,-.28,.36,2.11,.29,'skin_dark',front='ojol_face')
    box(-.40,1.64,-.34,.40,2.14,-.27,'ojol_dark');box(-.40,2.05,-.34,.40,2.23,.35,'ojol_green')
    box(-.32,2.23,-.27,.32,2.30,.28,'ojol_green');box(-.40,2.02,.29,.40,2.08,.43,'visor')
    for side in (-1,1):
        x=side*.34;box(x-.065,1.64,-.25,x+.065,2.10,.31,'ojol_dark')
    box(-.28,.77,-.53,.28,1.36,-.22,'delivery_bag');box(-.29,1.35,-.54,.29,1.43,-.21,'ojol_dark')
    return list(FACES)

def bapak_tetangga():
    FACES.clear();short_legs('neighbour_shorts','skin_dark','shoe')
    # Stepped rectilinear belly, not a sphere. Shirt follows the voxel mass.
    box(-.35,.72,-.23,.35,1.39,.25,'singlet',front='singlet_front')
    box(-.39,.82,-.24,.39,1.20,.34,'singlet',front='singlet_front')
    box(-.32,.91,.34,.32,1.14,.43,'singlet',front='singlet_front')
    for side in (-1,1):
        p=3 if side<0 else 4;x=side*.45
        box(x-.12,.99,-.13,x+.12,1.36,.13,'skin_dark',p)
        box(x-.10,.75,-.10,x+.10,1.01,.12,'skin_dark',p);box(x-.11,.64,-.11,x+.11,.79,.14,'skin_dark',p)
    box(-.14,1.38,-.12,.14,1.54,.13,'skin_dark');cropped_head('neighbour_face','skin_dark','hair_black','bald')
    box(-.28,1.28,.22,-.16,1.44,.28,'tote');box(-.28,1.40,-.18,-.16,1.45,.23,'tote')
    return list(FACES)

def pekerja_kantoran():
    FACES.clear();shoes_and_legs('office_pants','shoe')
    box(-.30,.72,-.21,.30,1.42,.24,'office_batik',front='batik_front',back='batik_front')
    box(-.13,1.41,-.12,.13,1.54,.13,'skin');human_arms('office_batik','skin');cropped_head('office_face','skin','hair_black','side')
    for x in (-.08,.05):box(x,1.12,.24,x+.025,1.42,.26,'lanyard')
    box(-.075,1.04,.25,.075,1.16,.28,'badge');box(-.04,1.08,.28,.04,1.11,.29,'office_pants')
    box(.31,.48,.12,.61,.77,.28,'work_bag',4);box(.38,.77,.16,.54,.84,.23,'work_bag',4)
    return list(FACES)

MODELS={'tukang_parkir':tukang_parkir(),'anak_skena':anak_skena(),'pocong':pocong(),'kuntilanak':kuntilanak(),'anak_motor':anak_motor(),'ibu_daster':ibu_daster(),'ibu_hijab':ibu_hijab(),'anak_muda':anak_muda(),'mahasiswa':mahasiswa(),'bapak_tetangga':bapak_tetangga(),'ojol':ojol(),'pekerja_kantoran':pekerja_kantoran()}
COLS=8; W=COLS*T; H=math.ceil(len(TILES)/COLS)*T
ATLAS=Image.new('RGB',(W,H));IDX={}
for i,(name,im) in enumerate(TILES.items()):
    IDX[name]=i;ATLAS.paste(im,((i%COLS)*T,(i//COLS)*T))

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
    doc={'asset':{'version':'2.0','generator':'WARVA NPC Wave 3'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':name,'mesh':0}], 'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'TEXCOORD_0':2},'material':0}]}], 'materials':[{'pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1}}], 'textures':[{'sampler':0,'source':0}], 'samplers':[{'magFilter':9728,'minFilter':9728,'wrapS':33071,'wrapT':33071}], 'images':[{'bufferView':3,'mimeType':'image/png'}], 'buffers':[{'byteLength':len(data)}], 'bufferViews':views,'accessors':access}
    js=json.dumps(doc,separators=(',',':')).encode(); js+=b' '*(-len(js)%4)
    path.write_bytes(struct.pack('<III',0x46546c67,2,28+len(js)+len(data))+struct.pack('<II',len(js),0x4e4f534a)+js+struct.pack('<II',len(data),0x004e4942)+data)


def generate(root):
    root=Path(root); src=root/'src'; models=root/'assets/characters/models'; textures=root/'assets/characters/textures'
    for p in (src,models,textures):p.mkdir(parents=True,exist_ok=True)
    buf=io.BytesIO();ATLAS.save(buf,format='PNG');png=buf.getvalue();(textures/'npc-wave1-atlas.png').write_bytes(png)
    hdr=['// Generated by tools/build_npcs.py','#pragma once','namespace warva { namespace npc {',
         'struct Face { float p[9]; int part; float uv[6]; };',f'inline constexpr int atlasWidth={W}, atlasHeight={H};',
         'inline constexpr unsigned char atlasPixels[]={'+','.join(map(str,ATLAS.tobytes()))+'};']
    def nums(xs):return ','.join(f'{v:.6f}f' for v in xs)
    for name,fs in MODELS.items():
        glb(models/(name+'.glb'),name,fs,png)
        hdr.append(f'inline constexpr Face {name}[]={{')
        for ps,t,part,uv in fs:
            coords=[atlas_uv(t,x) for x in uv]
            hdr.append('{{'+nums(v for p in ps for v in p)+'},'+str(part)+',{'+nums(v for p in coords for v in p)+'}},')
        hdr.append('};');print(name,len(fs),'triangles')
    hdr.append('}}');(src/'NpcModels.h').write_text('\n'.join(hdr)+'\n')

# Only NPC visual data and the Scene3D rendering path are changed.
NPC_HELPERS=r'''// WARVA NPC Wave 1: textured, depth-tested geometry in world space.
void addVoxelNpc(Mesh& mesh, const npc::Face* faces, std::size_t count,
                 glm::vec3 base, float yaw, float phase, bool moving,
                 bool seated, bool ghost, bool attendant, bool floating = false) {
    constexpr float scale = 0.80f;
    if (floating) base.y += 0.12f + 0.055f * std::sin(phase);
    else if (ghost) base.y += moving ? 0.08f + 0.19f * std::abs(std::sin(phase)) : 0.04f;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& f = faces[i];
        glm::vec3 p[3];
        for (int j = 0; j < 3; ++j) {
            glm::vec3 v{f.p[3*j], f.p[3*j+1], f.p[3*j+2]};
            if (!ghost && f.part != 0) {
                const bool leg = f.part <= 2;
                const float pivot = leg ? 0.77f : 1.34f;
                float angle = 0.0f;
                if (seated) angle = leg ? -1.45f : -0.22f;
                else if (moving) angle = std::sin(phase) * 0.32f *
                    ((f.part == 1 || f.part == 4) ? 1.0f : -1.0f);
                if (attendant && f.part == 4) angle = -0.75f + 0.35f * std::sin(phase);
                const float y = v.y-pivot, z = v.z;
                v.y = pivot + y*std::cos(angle)-z*std::sin(angle);
                v.z = y*std::sin(angle)+z*std::cos(angle);
            }
            if (seated && !ghost) v.y -= 0.13f;
            p[j] = base + rotateY(v * scale, yaw);
        }
        const glm::vec3 cross = glm::cross(p[1]-p[0], p[2]-p[0]);
        const float length = glm::length(cross);
        if (length < 1e-8f) continue;
        const glm::vec3 n = cross / length;
        for (int j = 0; j < 3; ++j)
            mesh.vertices.push_back({p[j], n, glm::vec3(1.0f), 1.0f, 0.0f,
                                     {f.uv[2*j], f.uv[2*j+1]}});
    }
}

'''
NPC_CUSTOMER=r'''
    if (!character.player && character.npcStyle != NpcStyle::Legacy) {
        const bool floating = character.npcStyle == NpcStyle::Kuntilanak;
        const bool ghost = character.npcStyle == NpcStyle::Pocong || floating;
        const bool seated = character.state == CustomerState::Seated ||
                            character.state == CustomerState::OrderReady ||
                            character.state == CustomerState::Eating;
        const auto base = tileToWorld(character.position, 0.02f);
        const npc::Face* model = npc::anak_skena;
        std::size_t count = sizeof(npc::anak_skena)/sizeof(npc::Face);
        switch (character.npcStyle) {
        case NpcStyle::Pocong: model = npc::pocong; count = sizeof(npc::pocong)/sizeof(npc::Face); break;
        case NpcStyle::Kuntilanak: model = npc::kuntilanak; count = sizeof(npc::kuntilanak)/sizeof(npc::Face); break;
        case NpcStyle::AnakMotor: model = npc::anak_motor; count = sizeof(npc::anak_motor)/sizeof(npc::Face); break;
        case NpcStyle::IbuDaster: model = npc::ibu_daster; count = sizeof(npc::ibu_daster)/sizeof(npc::Face); break;
        case NpcStyle::IbuHijab: model = npc::ibu_hijab; count = sizeof(npc::ibu_hijab)/sizeof(npc::Face); break;
        case NpcStyle::AnakMuda: model = npc::anak_muda; count = sizeof(npc::anak_muda)/sizeof(npc::Face); break;
        case NpcStyle::Mahasiswa: model = npc::mahasiswa; count = sizeof(npc::mahasiswa)/sizeof(npc::Face); break;
        case NpcStyle::BapakTetangga: model = npc::bapak_tetangga; count = sizeof(npc::bapak_tetangga)/sizeof(npc::Face); break;
        case NpcStyle::Ojol: model = npc::ojol; count = sizeof(npc::ojol)/sizeof(npc::Face); break;
        case NpcStyle::PekerjaKantoran: model = npc::pekerja_kantoran; count = sizeof(npc::pekerja_kantoran)/sizeof(npc::Face); break;
        default: break;
        }
        addVoxelNpc(mesh, model, count, base, character.heading,
                    floating ? world.elapsed()*3.0f : character.walkPhase,
                    character.moving, seated, ghost, false, floating);
        // Keep the existing ready-order indicator and all service state logic.
        if (character.state == CustomerState::OrderReady) {
            const float bob = 0.08f + std::sin(world.elapsed()*4.5f +
                static_cast<float>(character.id))*0.06f;
            addBox(mesh, base+glm::vec3(0.0f,2.16f+bob,0.0f),
                   {0.075f,0.075f,0.075f},{1.0f,0.80f,0.32f},1.0f,1.0f);
            addBox(mesh, base+glm::vec3(0.0f,2.16f+bob,0.0f),
                   {0.11f,0.02f,0.02f},{1.0f,0.92f,0.60f},1.0f,1.0f);
        }
        return;
    }
'''
NPC_PARKING=r'''void addParkingAttendant(Mesh& mesh, const World& world) {
    addVoxelNpc(mesh, npc::tukang_parkir,
                sizeof(npc::tukang_parkir)/sizeof(npc::Face),
                tileToWorld(world.parkingAttendant(), 0.02f),
                0.25f, world.elapsed()*5.0f, false, false, false, true);
}'''

def once(s,old,new,path):
    if s.count(old)!=1: raise ValueError(f'{path}: expected one match for {old[:85]!r}, found {s.count(old)}. No files changed.')
    return s.replace(old,new,1)

def rewrite(path,s):
    def r(old,new):
        nonlocal s
        s=once(s,old,new,path)
    if path=='src/World.h':
        r('struct Character {','enum class NpcStyle { Legacy, AnakSkena, Pocong, Kuntilanak, AnakMotor, IbuDaster, IbuHijab, AnakMuda, Mahasiswa, BapakTetangga, Ojol, PekerjaKantoran };\n\nstruct Character {')
        r('    int variant = 0; // 0 = player/staff, 3 = customer','    NpcStyle npcStyle = NpcStyle::Legacy;\n    int variant = 0; // 0 = player/staff, 3 = customer')
    elif path=='src/World.cpp':
        r('    customer.variant = 3;', '''    customer.variant = 3;
    // Deterministic visual selection from unique id; no additional calls
    // to the simulation RNG (keeps the existing gameplay RNG sequence).
    const unsigned visualRoll = (static_cast<unsigned>(customer.id) * 2654435761u) >> 27;
    customer.npcStyle = visualRoll == 0 ? NpcStyle::Pocong :
                        visualRoll == 1 ? NpcStyle::Kuntilanak :
                        visualRoll < 6 ? NpcStyle::AnakSkena :
                        visualRoll < 10 ? NpcStyle::AnakMotor :
                        visualRoll < 14 ? NpcStyle::IbuDaster :
                        visualRoll < 17 ? NpcStyle::IbuHijab :
                        visualRoll < 20 ? NpcStyle::AnakMuda :
                        visualRoll < 23 ? NpcStyle::Mahasiswa :
                        visualRoll < 26 ? NpcStyle::BapakTetangga :
                        visualRoll < 29 ? NpcStyle::Ojol : NpcStyle::PekerjaKantoran;''')
    elif path=='src/Scene3D.h':
        r('        float emissive = 0.0f;','        float emissive = 0.0f;\n        glm::vec2 npcUV{-1.0f, -1.0f}; // negative: existing untextured world')
        r('    GLint eyeLocation_ = -1;','    GLint eyeLocation_ = -1;\n    GLint npcAtlasLocation_ = -1;\n    GLuint npcAtlas_ = 0;')
    elif path=='src/Scene3D.cpp':
        r('#include "Camera.h"','#include "Camera.h"\n#include "NpcModels.h"')
        signature='void addCharacter(Mesh& mesh, const World& world, const Character& character) {'
        r(signature,NPC_HELPERS+signature+NPC_CUSTOMER)
        start=s.index('void addParkingAttendant(Mesh& mesh, const World& world) {'); end=s.index('\n}\n',start)+2
        s=s[:start]+NPC_PARKING+s[end:]
        r('layout (location = 4) in float aEmissive;','layout (location = 4) in float aEmissive;\nlayout (location = 5) in vec2 aNpcUV;')
        r('out float vEmissive;','out float vEmissive;\nout vec2 vNpcUV;')
        r('    vEmissive = aEmissive;','    vEmissive = aEmissive;\n    vNpcUV = aNpcUV;')
        r('in float vEmissive;','in float vEmissive;\nin vec2 vNpcUV;')
        r('uniform vec3 uEye;','uniform vec3 uEye;\nuniform sampler2D uNpcAtlas;')
        r('    vec3 n = normalize(vNormal);','''    vec3 n = normalize(vNormal);
    if (vNpcUV.x >= 0.0) {
        vec3 texel = texture(uNpcAtlas, vNpcUV).rgb;
        float diffuse = max(dot(n, normalize(vec3(-0.35,0.65,0.68))),0.0);
        float light = 0.57 + 0.43*floor(clamp(diffuse,0.0,1.0)*3.0+0.0001)/3.0;
        FragColor = vec4(texel * light, 1.0);
        return;
    }''')
        r('    eyeLocation_ = litShader_.uniformLocation("uEye");','''    eyeLocation_ = litShader_.uniformLocation("uEye");
    npcAtlasLocation_ = litShader_.uniformLocation("uNpcAtlas");
    if (npcAtlasLocation_ < 0) { error = "NPC shader uniform missing"; return false; }
    glGenTextures(1, &npcAtlas_);
    if (!npcAtlas_) { error = "NPC atlas allocation failed"; return false; }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, npcAtlas_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, npc::atlasWidth, npc::atlasHeight,
                 0, GL_RGB, GL_UNSIGNED_BYTE, npc::atlasPixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);''')
        r('    litShader_.destroy();','    if (npcAtlas_) glDeleteTextures(1, &npcAtlas_);\n    npcAtlas_ = 0;\n    litShader_.destroy();')
        r('reinterpret_cast<void*>(offsetof(Vertex, emissive)));','''reinterpret_cast<void*>(offsetof(Vertex, emissive)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, npcUV)));''')
        r('    litShader_.use();','''    litShader_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, npcAtlas_);
    glUniform1i(npcAtlasLocation_, 0);''')
        r('    drawMesh(litVao_, dynamicMesh_.vertices.size());','    drawMesh(litVao_, dynamicMesh_.vertices.size());\n    glBindTexture(GL_TEXTURE_2D, 0);')
    return s

PATCHED=('src/World.h','src/World.cpp','src/Scene3D.h','src/Scene3D.cpp')

def install(root):
    root=Path(root).resolve()
    if not (root/'CMakeLists.txt').is_file() or any(not (root/p).is_file() for p in PATCHED):
        raise SystemExit('Run from the WARVA repository root. No files changed.')
    changed={}
    world_h=(root/'src/World.h').read_text()
    old_enum='enum class NpcStyle { Legacy, AnakSkena, Pocong, Kuntilanak, AnakMotor, IbuDaster, IbuHijab };'
    new_enum='enum class NpcStyle { Legacy, AnakSkena, Pocong, Kuntilanak, AnakMotor, IbuDaster, IbuHijab, AnakMuda, Mahasiswa, BapakTetangga, Ojol, PekerjaKantoran };'
    old_roll='const unsigned visualRoll = (static_cast<unsigned>(customer.id) * 2654435761u) >> 27;\n    customer.npcStyle = visualRoll == 0 ? NpcStyle::Pocong :\n                        visualRoll == 1 ? NpcStyle::Kuntilanak :\n                        visualRoll < 9 ? NpcStyle::AnakSkena :\n                        visualRoll < 16 ? NpcStyle::AnakMotor :\n                        visualRoll < 23 ? NpcStyle::IbuDaster :\n                        visualRoll < 30 ? NpcStyle::IbuHijab : NpcStyle::Legacy;'
    new_roll='const unsigned visualRoll = (static_cast<unsigned>(customer.id) * 2654435761u) >> 27;\n    customer.npcStyle = visualRoll == 0 ? NpcStyle::Pocong :\n                        visualRoll == 1 ? NpcStyle::Kuntilanak :\n                        visualRoll < 6 ? NpcStyle::AnakSkena :\n                        visualRoll < 10 ? NpcStyle::AnakMotor :\n                        visualRoll < 14 ? NpcStyle::IbuDaster :\n                        visualRoll < 17 ? NpcStyle::IbuHijab :\n                        visualRoll < 20 ? NpcStyle::AnakMuda :\n                        visualRoll < 23 ? NpcStyle::Mahasiswa :\n                        visualRoll < 26 ? NpcStyle::BapakTetangga :\n                        visualRoll < 29 ? NpcStyle::Ojol : NpcStyle::PekerjaKantoran;'
    anchor='        case NpcStyle::IbuHijab: model = npc::ibu_hijab; count = sizeof(npc::ibu_hijab)/sizeof(npc::Face); break;'
    new_cases='\n        case NpcStyle::AnakMuda: model = npc::anak_muda; count = sizeof(npc::anak_muda)/sizeof(npc::Face); break;\n        case NpcStyle::Mahasiswa: model = npc::mahasiswa; count = sizeof(npc::mahasiswa)/sizeof(npc::Face); break;\n        case NpcStyle::BapakTetangga: model = npc::bapak_tetangga; count = sizeof(npc::bapak_tetangga)/sizeof(npc::Face); break;\n        case NpcStyle::Ojol: model = npc::ojol; count = sizeof(npc::ojol)/sizeof(npc::Face); break;\n        case NpcStyle::PekerjaKantoran: model = npc::pekerja_kantoran; count = sizeof(npc::pekerja_kantoran)/sizeof(npc::Face); break;'
    upgrading=old_enum in world_h
    if new_enum in world_h:
        raise SystemExit('Wave 3 already installed. No files changed.')
    try:
        for path in PATCHED:
            data=(root/path).read_text()
            if not upgrading:
                if 'NpcStyle' in data or 'NpcModels.h' in data or 'npcAtlas_' in data:
                    raise ValueError(f'{path}: unrecognized existing NPC patch; install Wave 2 first. No files changed.')
                changed[path]=rewrite(path,data)
            elif path=='src/World.h':
                changed[path]=once(data,old_enum,new_enum,path)
            elif path=='src/World.cpp':
                changed[path]=once(data,old_roll,new_roll,path)
            elif path=='src/Scene3D.cpp':
                changed[path]=once(data,anchor,anchor+new_cases,path)
            else:
                if 'npcAtlas_' not in data: raise ValueError('Missing Wave 2 atlas state; no files changed.')
    except (ValueError,IndexError) as e: raise SystemExit(str(e))
    with tempfile.TemporaryDirectory(prefix='warva-npc-') as tmp:
        stage=Path(tmp);generate(stage)
        for p,s in changed.items(): (stage/p).write_text(s)
        (stage/'tools').mkdir();(stage/'tools/build_npcs.py').write_bytes(Path(__file__).read_bytes())
        paths=[p.relative_to(stage) for p in stage.rglob('*') if p.is_file()]
        original={p:(root/p).read_bytes() if (root/p).exists() else None for p in paths}
        try:
            for p in paths:
                dest=root/p;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes((stage/p).read_bytes())
        except BaseException:
            for p,b in original.items():
                if b is not None:(root/p).write_bytes(b)
                else:(root/p).unlink(missing_ok=True)
            raise
    print('Installed NPC Wave 3 (12 models). Bapak/Emak unchanged. Review git diff, then rebuild.')

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--install',action='store_true');p.add_argument('--root',type=Path);args=p.parse_args()
    if args.install:install(args.root or Path.cwd())
    else:generate(args.root or Path(__file__).resolve().parents[1])
if __name__=='__main__':main()
