"""Build local assets from a pinned, separately obtained upstream checkout."""
import hashlib
import json
import math
import random
import struct
import subprocess
import sys
from pathlib import Path
from prepare_visuals import main as prepare_visuals

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'.tools'))

def chunk(name, data):
    return name+struct.pack('>I',len(data))+data+(b'\0' if len(data)%2 else b'')

def main():
    import imageio_ffmpeg
    out = ROOT/'dist/ArcomageHD/Data'
    out.mkdir(parents=True, exist_ok=True)
    manifest = {'source': 'arcomage/arcomage-hd@efa3ea4120ce2aef4625c50d492a733cf3afbbf7', 'sounds': [], 'cards': 102}
    prepare_visuals()
    ffmpeg=imageio_ffmpeg.get_ffmpeg_exe()
    for src in sorted((ROOT/'upstream/assets/sfx').glob('*.mp3')):
        raw=subprocess.check_output([ffmpeg,'-v','error','-i',str(src),'-ac','1','-ar','22050','-f','s16le','-'])
        samples=struct.unpack('<%dh'%(len(raw)//2),raw)
        rng=random.Random(0)
        pcm=bytes(max(-128,min(127,math.floor((n/256)+(rng.random()-rng.random())+0.5)))&255 for n in samples)
        if len(pcm)%2: pcm+=b'\0'
        vhdr=struct.pack('>IIIHBBI',len(pcm),0,0,22050,1,0,65536)
        body=b'8SVX'+chunk(b'VHDR',vhdr)+chunk(b'BODY',pcm)
        target=out/(src.stem+'.8svx')
        target.write_bytes(b'FORM'+struct.pack('>I',len(body))+body)
        manifest['sounds'].append({'file':target.name,'samples':len(pcm),'rate':22050,'source_sha256':hashlib.sha256(src.read_bytes()).hexdigest(),'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
    manifest['screen']={'width':640,'height':512,'depth':8,'mode':'DBLPAL High Res No Flicker','display_id':'0x000A9004','interlaced':False,'renderer':'BOB fallback when bitplane fetch overlaps sprite DMA; hybrid in suitable modes','card_width':96,'card_height':170}
    manifest['motion']={'sprite_channels':[2,3],'source_width':48,'source_height':170,'output_width':96,'output_height':170,'visible_colours':15,'palette_bank':0,'steps':30,'easing':'smoothstep','stopped_colours':256}
    manifest['motion']['minimum_ddfstrt']='0x0024'
    manifest['motion']['connected_dblpal_renderer']='BOB'
    manifest['unaffordable_faces']='CardsDim2.bin'
    manifest['visuals']=[{'file':p.name,'size':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(out.glob('*2.bin'))]
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2))
    print('Converted original scene, 102 complete card faces and %d uncompressed mono 22050 Hz 8SVX sounds'%len(manifest['sounds']))

if __name__=='__main__': main()
