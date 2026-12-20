"""Generate the RGDS portrait cabinet and layouts, without editing single-screen profiles."""
import argparse
import copy
import hashlib
import json
import math
from pathlib import Path
import struct
from tools.tabletop.editor import profiles, room

ROOT = Path(__file__).resolve().parents[2]
SYSTEMS = profiles.SYSTEMS
CAMERA = dict(position=[0, 45, 1900], target=[0, -64, 0], fov=36)
SHELVES = (-180, -330, -510, -609)
SHELF_FRONTS = (184, 146, 174, 197)
FEET = -632
TRAY_Z = 216
TRAY_Y = -582
FIRST_ROW, SECOND_ROW, THIRD_ROW, BASE = SHELVES
HOME_MODELS = {
    # Horizontal position, height of the contact surface, depth, and pitch.
    'snes': (-158, FIRST_ROW, 35, 0), 'n64': (158, FIRST_ROW, 60, 0),
    'nes': (-158, SECOND_ROW, 35, 0), 'md': (158, SECOND_ROW, 60, 0),
    'psx': (-173, THIRD_ROW, 28, 0), 'gb': (-10, THIRD_ROW, 84, -65),
    'gbc': (106, THIRD_ROW, 84, -65), 'gba': (228, THIRD_ROW, 108, 0),
    'nds': (0, TRAY_Y, TRAY_Z, 51), 'psp': (-167, BASE, 95, 0),
    'pico8': (167, BASE, 90, 0),
}


def console_bottom(root,model,rx=0):
    units={'snes':1.6,'n64':1.5,'nes':196/120,'md':224/109,'psx':1.6,'gb':1.8666667,
           'gbc':2.1538462,'gba':224/82,'nds':3.037594,'psp':2.8335301,'pico8':2.2}
    path=root/'consoles'/model/'model.mesh'
    local=root/'local-models/consoles'/model/'model.mesh'
    if model=='gba' and local.is_file():path=local
    data=path.read_bytes();count=struct.unpack_from('<I',data,8)[0]
    stride=36 if data[:8]==b'SCTOON2\0' else 44
    angle=math.radians(rx+(90 if model=='psp' else 0));c,s=math.cos(angle),math.sin(angle)
    return min((struct.unpack_from('<f',data,20+i*stride+4)[0]*c-
                struct.unpack_from('<f',data,20+i*stride+8)[0]*s)/units[model] for i in range(count))


def cartridge_bottom(root,model,rx=0):
    units={'snes':1.6,'n64':1.5,'nes':196/120,'md':224/109,'gb':1.8666667,
           'gbc':2.1538462,'gba':224/82,'nds':2.75,'pico8':2.2}
    if model not in units:return 0
    data=(root/'consoles'/model/'media.mesh').read_bytes();count=struct.unpack_from('<I',data,8)[0]
    stride=36 if data[:8]==b'SCTOON2\0' else 44
    c,s=math.cos(math.radians(rx)),math.sin(math.radians(rx))
    return min((struct.unpack_from('<f',data,20+i*stride+4)[0]*c-
                struct.unpack_from('<f',data,20+i*stride+8)[0]*s)/units[model] for i in range(count))


def at(x=0, y=0, z=0, rx=0, ry=0, rz=0):
    return dict(position=[x, y, z], rotation=[rx, ry, rz])


def home_placements(root):
    return {
        model: at(x, shelf - console_bottom(root, model, tilt), z, rx=tilt)
        for model, (x, shelf, z, tilt) in HOME_MODELS.items()
    }


def cabinet(folder):
    """Original solid walnut cabinet: full geometry, no replacement console assets."""
    vertices, indices = [], []

    def slab(x0, y0, z0, x1, y1, z1, color):
        points = [(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),
                  (x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
        for face, normal in [((0,3,2,1),(0,0,-1)),((4,5,6,7),(0,0,1)),
                             ((0,4,7,3),(-1,0,0)),((1,2,6,5),(1,0,0)),
                             ((0,1,5,4),(0,-1,0)),((3,7,6,2),(0,1,0))]:
            start=len(vertices)
            for i, uv in zip(face, [(0,0),(1,0),(1,1),(0,1)]):
                vertices.append((*points[i],*normal,*color,*uv))
            indices.extend(start+i for i in (0,1,2,0,2,3))

    wood=(.34,.20,.115); edge=(.55,.37,.21); dark=(.15,.095,.060)
    slab(-330,-20,-205,330,0,205,edge)
    slab(-316,FEET+18,-190,-296,-20,180,wood)
    slab(296,FEET+18,-190,316,-20,180,wood)
    slab(-296,SHELVES[-1],-194,296,-20,-180,dark)
    # Shallow upper ledges leave a clear sightline to taller hardware below.
    for y,front in zip(SHELVES,SHELF_FRONTS):
        slab(-296,y-12,-180,296,y,front-8,wood)
        slab(-296,y-12,front-8,296,y,front,edge)
    for x in (-280,250):
        slab(x,FEET,-165,x+30,SHELVES[-1],165,dark)
    for x in (-92,78):
        slab(x,BASE,161,x+14,TRAY_Y-9,194,wood)
    slab(-110,TRAY_Y-9,175,110,TRAY_Y,TRAY_Z+45,edge)
    folder.mkdir(parents=True,exist_ok=True)
    content=struct.pack('<8sIII',b'SCTABL1\0',len(vertices),len(indices),0)
    content+=b''.join(struct.pack('<11f',*v) for v in vertices)
    content+=struct.pack('<%dH'%len(indices),*indices)
    (folder/'portrait.mesh').write_bytes(content)
    bounds=[[-330,FEET,-205],[330,0,TRAY_Z+45]]
    (folder/'scene.txt').write_text('SCTABLETOP1 1\n'+' '.join(map(str,sum(bounds,[])))+'\n0 0 0 0 0 0\nportrait.mesh - 0\n')
    (folder/'scene.json').write_text(json.dumps(dict(version=1,key='tv-stand',bounds=bounds,
        source='Original Slotted RGDS portrait cabinet; tools/tabletop/rgds.py',license='MIT',
        dimensionsMM=dict(width=660,height=-FEET,depth=TRAY_Z+250)),indent=2)+'\n')


def generate(output, durable):
    output,durable=Path(output),Path(durable)
    layouts=output/'layouts';layouts.mkdir(parents=True,exist_ok=True)
    durable.mkdir(parents=True,exist_ok=True)
    cabinet(output/'tv-stand')
    records={}
    consoles=home_placements(output.parent)

    def save(key,value,serializer):
        path=durable/(key+'.json')
        if path.exists():
            value=json.loads(path.read_text())  # saved cameras/layouts always win
        else:
            value=copy.deepcopy(value)
            path.write_text(json.dumps(value,indent=2)+'\n')
        name=key+('.world' if key=='room' else '.scene')
        text=serializer(value);(layouts/name).write_text(text)
        records[name]=hashlib.sha256(text.encode()).hexdigest()

    for tv in ('panasonic','pvm','oldtv'):
        # Each television stays at its original physical dimensions and quality.
        status_y={'panasonic':454.4,'pvm':336.5,'oldtv':304.2}[tv]
        status_z={'panasonic':160,'pvm':177,'oldtv':87}[tv]
        objects=dict(table=at(),tv=at(z=30),status=at(y=status_y,z=status_z))
        for system in SYSTEMS:
            nodes=copy.deepcopy(objects);nodes['console']=at(y=SHELVES[0]-console_bottom(output.parent,system),z=20)
            lean=-55 if system=='nes' else 0
            rest=cartridge_bottom(output.parent,system,lean)
            for i in range(8):
                nodes['cart'+str(i)]=at((i%4-1.5)*140,SHELVES[1+i//4]-rest,100,rx=lean)
            value=dict(version=1,system=system,tv=tv,viewport=dict(width=640,height=960),
                camera=CAMERA,objects=nodes,table=dict(model='tv-stand',scale=[1,1,1]),
                browseView='all',cameras={key:CAMERA for key in ('all','tv','cartridge','console','inspect')},transitionSeconds=.4)
            save(system+'-'+tv,value,profiles.native_text)
        home=dict(version=1,kind='home',tv=tv,viewport=dict(width=640,height=960),camera=CAMERA,screen=CAMERA,
                  objects=objects,table=dict(model='tv-stand',scale=[1,1,1]),consoles=consoles,transitionSeconds=.4,follow=0)
        save('home-'+tv,home,room.native_text)
    world=dict(version=1,kind='room',floor=0,bounds=dict(left=-4000,right=4000,back=-3500,front=4000,height=3000),
               tables={'tv-stand':at(y=-FEET)},paths=[],
               surfaces=dict(floor=dict(color=[.18,.20,.23],tile=1000),wall=dict(color=[.10,.14,.19],tile=1000)))
    save('room',world,room.native_text)
    (output/'portrait-profile.json').write_text(json.dumps(dict(version=1,logicalSize=[640,960],
        cameraCount=2,panelSlices=[[0,0,640,480],[0,480,640,480]],files=records),indent=2)+'\n')
    return records


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    parser.add_argument('--durable',type=Path,default=ROOT/'scene-layouts/rgds')
    args=parser.parse_args()
    print(json.dumps(dict(layouts=len(generate(args.output,args.durable)),cameraCount=2,logicalSize=[640,960])))
