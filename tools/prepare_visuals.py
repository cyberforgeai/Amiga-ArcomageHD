"""Prepare the original scene and complete readable card faces for PAL hires lace.

Large atlases stay in Fast RAM at runtime; only small blitter staging images
and masked tower textures are resident in Chip RAM.
"""
import json
import re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps, ImageEnhance

ROOT=Path(__file__).resolve().parents[1]
IMG=ROOT/'upstream/assets/img'
OUT=ROOT/'dist/ArcomageHD/Data'
BASE=[(13,18,24),(246,231,194),(30,26,23),(104,97,79),
      (164,69,55),(69,104,144),(76,111,63),(208,164,72),
      (27,35,39),(101,66,43),(179,126,83),(218,196,154),
      (160,33,43),(42,64,117),(42,73,43),(235,215,174)]
CARD_W,CARD_H=96,170

def pal_image(colors):
    p=Image.new('P',(1,1))
    p.putpalette(sum((list(c) for c in colors),[])+list(colors[0])*(256-len(colors)))
    return p

def indexed(img,colors,card=False):
    q=img.convert('RGB').quantize(palette=pal_image(colors),dither=Image.Dither.FLOYDSTEINBERG)
    pixels=[n if n<len(colors) else 0 for n in q.getdata()]
    if card: pixels=[8 if n==0 else n for n in pixels]
    q.putdata(pixels)
    return q

def planar(img,depth):
    w,h=img.size
    assert w%16==0
    data=list(img.getdata());out=bytearray()
    for plane in range(depth):
        for y in range(h):
            for x in range(0,w,8):
                out.append(sum(((data[y*w+x+b]>>plane)&1)<<(7-b) for b in range(8)))
    return bytes(out)

def sprite_face(img):
    # 48 source pixels at 70 ns cover 96 DBLPAL pixels at 35 ns. The remaining
    # 16 columns of the 64-pixel sprite are transparent. Bank zero shares BASE
    # with the screen, so no visible palette entries need to be changed.
    small=indexed(img.resize((48,CARD_H),Image.Resampling.BOX),BASE,True)
    padded=Image.new('P',(64,CARD_H),0);padded.putpalette(pal_image(BASE).getpalette())
    padded.paste(small,(0,0));return planar(padded,4)

def write_masked(name,img,colors):
    rgb=Image.new('RGB',img.size,BASE[0]);rgb.paste(img,mask=img.getchannel('A'))
    mask=img.getchannel('A').point(lambda n: 1 if n>=128 else 0)
    q=indexed(rgb,colors)
    (OUT/name).write_bytes(planar(q,8)+planar(mask,1))

def wrap(draw,text,font,width):
    lines=[];line=''
    for word in text.split():
        if draw.textlength(word,font=font)>width:
            raise ValueError('Word does not fit: '+word)
        candidate=(line+' '+word).strip()
        if line and draw.textlength(candidate,font=font)>width:
            lines.append(line);line=word
        else:line=candidate
    if line:lines.append(line)
    return lines

def centered(draw,text,y,font,fill,width=CARD_W):
    draw.text(((width-draw.textlength(text,font=font))/2,y),text,font=font,fill=fill,stroke_width=0)

def main():
    OUT.mkdir(parents=True,exist_ok=True);(ROOT/'build').mkdir(exist_ok=True)
    fontfile=ROOT/'upstream/assets/font/RobotoCondensed-Bold.woff'
    title=ImageFont.truetype(str(fontfile),12)
    descfont=ImageFont.truetype(str(fontfile),11)
    labels=ImageFont.truetype(str(fontfile),11)
    # No sprite bank is reserved. Learn a shared 256-colour palette from the
    # actual scene, tower textures and every card illustration.
    sample=Image.new('RGB',(704,1300))
    sample.paste(Image.open(IMG/'bg.webp').resize((704,330)),(0,0))
    for i in range(102):
        sample.paste(Image.open(IMG/f'cards/{i}.webp').resize((88,60)),((i%8)*88,330+(i//8)*60))
    for i,name in enumerate(('tower_red.webp','tower_blue.webp','tower.webp','wall.webp')):
        sample.paste(Image.open(IMG/name).convert('RGB').resize((176,190)),(i*176,1110))
    adaptive=sample.quantize(colors=240,method=Image.Quantize.MEDIANCUT).getpalette()[:720]
    colors=BASE+[tuple(adaptive[i:i+3]) for i in range(0,720,3)]
    background=Image.new('RGB',(640,512),BASE[0])
    background.paste(Image.open(IMG/'bg.webp').resize((640,331),Image.Resampling.LANCZOS),(0,0))
    d=ImageDraw.Draw(background)
    d.rectangle((0,0,639,21),fill=(23,26,23))
    d.rectangle((0,314,639,511),fill=BASE[14])
    d.rectangle((0,314,639,315),fill=BASE[7])
    for x in (10,548):
        for i,name in enumerate(('QUARRY','MAGIC','DUNGEON')):
            y=43+i*76
            tint=BASE[4+i]
            d.rectangle((x,y,x+81,y+67),fill=tint,outline=BASE[7],width=1)
            resource=Image.open(IMG/f'res_{i+1}.webp').resize((78,35),Image.Resampling.LANCZOS)
            background.paste(resource,(x+2,y+2))
            d.rectangle((x+1,y+38,x+80,y+66),fill=BASE[11])
            d.text((x+4,y+38),name,font=labels,fill=BASE[2])
    bg=indexed(background,colors)
    (OUT/'Background2.bin').write_bytes(planar(bg,8))
    # Full card faces: name, illustration, complete effect and resource cost.
    source=(ROOT/'src/cards.c').read_text(encoding='utf-8')
    quoted=r'("(?:\\.|[^"\\])*")'
    rows=re.findall(r'    \{'+quoted+r', '+quoted+r', (\d+), (\d+), (\d+), (\d+)\}',source)
    assert len(rows)==102
    atlas=bytearray();dim_atlas=bytearray();sprites=bytearray();dim_sprites=bytearray();previews=[];dim_previews=[];coverage=[]
    for i,(name,desc,kind,cost,_,_) in enumerate(rows):
        name,desc=json.loads(name),json.loads(desc);kind=int(kind)
        card=Image.new('RGB',(CARD_W,CARD_H),BASE[11]);d=ImageDraw.Draw(card)
        d.rectangle((0,0,95,CARD_H-1),outline=BASE[2],width=2)
        d.rectangle((2,2,93,26),fill=BASE[4+kind])
        names=wrap(d,name,title,88);assert len(names)<=2,(i,names)
        for line,text in enumerate(names):centered(d,text,3+line*11,title,BASE[1])
        picture=ImageOps.fit(Image.open(IMG/f'cards/{i}.webp'),(88,44),Image.Resampling.LANCZOS)
        card.paste(picture,(4,30));d.rectangle((3,29,92,74),outline=BASE[9])
        lines=wrap(d,desc,descfont,86)
        # No descriptions are truncated, including the longest conditional effects.
        assert len(lines)<=6,(i,desc,lines)
        for line,text in enumerate(lines):
            assert 80+line*11+d.textbbox((0,0),text,font=descfont)[3]<151,(i,text)
            centered(d,text,80+line*11,descfont,BASE[2])
        d.line((4,151,91,151),fill=BASE[9])
        centered(d,str(cost)+' '+('bricks','gems','recruits')[kind],154,title,BASE[2])
        q=indexed(card,colors);atlas.extend(planar(q,8));previews.append(q.convert('RGB'))
        sprites.extend(sprite_face(q.convert('RGB')))
        # A low-contrast, desaturated face marks insufficient resources. Render
        # it offline so unavailable cards cost no extra runtime blits or Chip RAM.
        washed=Image.blend(ImageEnhance.Color(q.convert('RGB')).enhance(0),Image.new('RGB',card.size,(125,130,128)),0.38)
        dim=indexed(washed,colors);dim_atlas.extend(planar(dim,8));dim_previews.append(dim.convert('RGB'))
        dim_sprites.extend(sprite_face(dim.convert('RGB')))
        coverage.append({'card':i,'name':name,'description_lines':len(lines),'complete':True})
    (OUT/'Cards2.bin').write_bytes(atlas)
    (OUT/'CardsDim2.bin').write_bytes(dim_atlas)
    (OUT/'SpriteCards2.bin').write_bytes(sprites)
    (OUT/'SpriteCardsDim2.bin').write_bytes(dim_sprites)
    back=Image.open(IMG/'cardback.webp').resize((96,CARD_H),Image.Resampling.LANCZOS)
    (OUT/'CardBack2.bin').write_bytes(planar(indexed(back,colors),8))
    (OUT/'SpriteBack2.bin').write_bytes(sprite_face(back.convert('RGB')))
    for color in ('red','blue'):
        roof=Image.open(IMG/f'tower_{color}.webp').resize((96,132),Image.Resampling.LANCZOS)
        write_masked('Tower'+color.title()+'2.bin',roof,colors)
    body=Image.open(IMG/'tower.webp').resize((64,284),Image.Resampling.LANCZOS).crop((0,0,64,144))
    (OUT/'TowerBody2.bin').write_bytes(planar(indexed(body,colors),8))
    wall=Image.open(IMG/'wall.webp').resize((32,265),Image.Resampling.LANCZOS).crop((0,0,32,168))
    write_masked('Wall2.bin',wall,colors)
    (ROOT/'src/palette.h').write_text('/* Shared 256-colour palette; no sprite reservation. */\nstatic const unsigned char palette[256][3] = {\n'+',\n'.join('    {%d,%d,%d}'%c for c in colors)+'\n};\n')
    preview=bg.convert('RGB')
    for slot,id in enumerate((43,87,58,42,7,6)):
        preview.paste(dim_previews[id] if int(rows[id][3])>7 else previews[id],(12+104*slot,322))
    preview.save(ROOT/'build/card-layout-preview.png')
    (ROOT/'build/card-text-coverage.json').write_text(json.dumps(coverage,indent=2))
    print('Prepared original background, masked towers/wall and 102 complete card faces; no truncated descriptions')

if __name__=='__main__':main()
