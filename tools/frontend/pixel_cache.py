"""Build an optional lossless QOI sidecar; never rewrites its authoritative PNG.

python -m tools.frontend.pixel_cache SOURCE.png OUTPUT.sqoi

Experimental only: runtime use requires SLOT_SCENE_PIXEL_CACHE=auto (adjacent
sidecars) or an explicit directory. Unset/off uses the original PNG.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
from PIL import Image

MAGIC=b'SLOTQOI1'

def build(source:Path,output:Path):
    source=Path(source).resolve();output=Path(output).resolve()
    manifest=output.with_suffix(output.suffix+'.json')
    if source==output or output.exists() or manifest.exists():raise FileExistsError('Choose a new cache output; source/original files are never overwritten')
    original=source.read_bytes()
    if len(original)<26 or original[:8]!=b'\x89PNG\r\n\x1a\n' or original[24]!=8 or original[25] not in (2,6):raise ValueError('Only 8-bit RGB/RGBA PNG sources are eligible; keep other formats unchanged')
    at=8
    while at+12<=len(original):
        length=struct.unpack('>I',original[at:at+4])[0];kind=original[at+4:at+8]
        if kind in (b'iCCP',b'gAMA',b'cHRM',b'sRGB',b'tRNS'):raise ValueError('Colour/alpha metadata requires platform-specific validation; keep its source decoder')
        at+=length+12
    with Image.open(io.BytesIO(original)) as image:
        if image.mode not in ('RGB','RGBA') or not 0<image.width<=4096 or not 0<image.height<=4096:raise ValueError('Cache dimensions/mode are outside this prepared-texture profile')
        if image.getexif().get(274,1)!=1:raise ValueError('Keep the original decoder for oriented images')
        image.load();pixels=image.tobytes();encoded=io.BytesIO();image.save(encoded,format='QOI');qoi=encoded.getvalue()
        # Independent decode round-trip before writing any artifact.
        with Image.open(io.BytesIO(qoi)) as decoded:
            if decoded.mode!=image.mode or decoded.size!=image.size or decoded.tobytes()!=pixels:raise ValueError('QOI pixel round-trip differs')
        metadata=dict(version=1,source=str(source),sourceSHA256=hashlib.sha256(original).hexdigest(),pixelSHA256=hashlib.sha256(pixels).hexdigest(),qoiSHA256=hashlib.sha256(qoi).hexdigest(),width=image.width,height=image.height,mode=image.mode,sourceBytes=len(original),payloadBytes=len(qoi))
    packet=MAGIC+bytes.fromhex(metadata['sourceSHA256'])+bytes.fromhex(metadata['qoiSHA256'])+struct.pack('<I',len(qoi))+qoi
    output.parent.mkdir(parents=True,exist_ok=True)
    with output.open('xb') as f:f.write(packet)
    with manifest.open('x',encoding='utf-8') as f:json.dump(metadata,f,indent=2);f.write('\n')
    return metadata

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('source',type=Path);parser.add_argument('output',type=Path);args=parser.parse_args()
    print(json.dumps(build(args.source,args.output),indent=2))
if __name__=='__main__':main()
