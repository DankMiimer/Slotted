"""Dispatch/fetch the temporary Slotted GUI trial, compatible with transition_ui_checks.

python -m tools.slotted.trial
SLOT_TRANSITION_BUILD=build/slotted-phase2 python -m tools.tabletop.transition_ui_checks smoke
python -m tools.slotted.trial --fetch
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import tarfile
import time
import uuid
from tools.tabletop.device_probe import Remote, ROOT
from tools.slotted.install import package

BASE = ROOT / 'build/slotted-phase2'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fetch', action='store_true')
    parser.add_argument('--build', type=Path, default=BASE, help='Candidate/evidence directory; must contain frontend-candidate')
    parser.add_argument('--startup', choices=('console','home'), default='console')
    parser.add_argument('--motion',choices=('full','reduced'),help='Temporary Slotted object-motion preference; snapshot restores it')
    parser.add_argument('--tv',choices=('panasonic','pvm','oldtv','retro'),help='Temporary home TV preference; snapshot restores it')
    parser.add_argument('--all-models',action='store_true',help='Temporarily show hidden modelled systems for coverage; snapshot restores visibility')
    parser.add_argument('--asset-pool',choices=('on','off'),help='Controlled shared-geometry A/B; changes only the temporary frontend environment')
    parser.add_argument('--home-console',choices=('snes','n64','nes','md','megadrive','genesis','psx','gb','gbc','gba','nds','psp','pico8'),help='Temporary remembered home console and console focus for repeatable routes; snapshot restores both')
    parser.add_argument('--gpu-budget-mb',type=int,choices=(256,512,768,1024),help='Temporary scene cache estimate for matched A/B; default uses physical RAM')
    parser.add_argument('--decode-queue',choices=('bounded','legacy'),help='Temporary startup/return decode scheduling for controlled A/B')
    parser.add_argument('--decode-budget-mb',type=int,choices=(32,64,256),help='Temporary startup/return queue ceiling; never raises the detected device allowance')
    parser.add_argument('--label-cache',choices=('off','on'),help='Temporary recently viewed label residency for matched A/B; game handoff releases it')
    parser.add_argument('--return-models',choices=('off','on'),help='Temporary console/media texture predecode on game return, within the existing byte budget')
    parser.add_argument('--status-reads',choices=('legacy','snapshot'),help='Temporary status-widget constructor lookup for controlled A/B')
    parser.add_argument('--watcher-probe',action='store_true',help='Permit an explicit 5-second watcher-lock pulse armed by the checker on tmpfs')
    parser.add_argument('--gpu-timing',action='store_true',help='Enable existing nonblocking GPU timer queries in temporary tmpfs frame logs, when supported')
    parser.add_argument('--frame-idle',choices=('on','off'),help='Temporary quiet-main-menu adaptive frame scheduling for controlled A/B')
    parser.add_argument('--pixel-cache',help='Experimental prepared-pixel cache (default off): off, auto, or an absolute directory under /userdata/system/slot-dev/')
    parser.add_argument('--index-batch',type=int,choices=(0,3072,12288),help='Temporary rendering experiment; 0 is the monolithic reference')
    parser.add_argument('--scene-direct',choices=('on','off'),help='Temporary A/B: output the scene buffer uncomposited when no screen is in view (off always composites)')
    parser.add_argument('--partial-probe',action='store_true',help='Diagnostic only: time throwaway passes before each partial re-render (adds GPU work)')
    parser.add_argument('--scene-shader',choices=('plain','generic'),help='Temporary A/B: plain programs for the common draw state (generic always uses the full program)')
    parser.add_argument('--return-upload',choices=('on','off'),help='Temporary A/B: upload the remembered room\'s textures during the frontend\'s game return (default off: uploads inside the open)')
    parser.add_argument('--png-decoder',choices=('wuffs','sdl'),help='Temporary A/B: PNG texture decoder (default wuffs for 8-bit RGB/RGBA PNGs; sdl uses SDL_image for all)')
    parser.add_argument('--font-batch',choices=('on','off'),help='Temporary A/B: post-game font rebuild uploads (default on: one upload per font texture; off: one per glyph)')
    parser.add_argument('--home-prefetch',choices=('on','off'),help='Temporary A/B: prepare the focused home console\'s room in the background (default on)')
    parser.add_argument('--upload-stripes',choices=('on','off'),help='Temporary A/B: prefetch uploads large images in paced row stripes (default on; off: one call)')
    parser.add_argument('--screensaver',type=int,metavar='MS',help='Temporary screensaver delay (5000-120000 ms) for the checker\'s idle/wake step; snapshot restores it')
    parser.add_argument('--style',choices=('realistic','cel'),help='Temporary console model style; snapshot restores it')
    parser.add_argument('--color',choices=('original','black','white','red','blue','purple','green','yellow'),help='Temporary console colour; snapshot restores it')
    parser.add_argument('--recover-channels-from', help='Prior completed trial session with verified extra channel baselines')
    parser.add_argument('--upload-gate', action='store_true', help='Permit editor upload tests; restore startup activation as well as theme/data afterward')
    args = parser.parse_args()
    base=args.build.resolve()
    remote = Remote()
    if args.fetch:
        saved = json.loads((base / 'trial-job.json').read_text())
        job = saved['job']
        state = json.loads(remote.python('from pathlib import Path; print((Path(' + repr(job) + ")/'status.json').read_text())"))
        print(json.dumps({k: state[k] for k in ('state', 'message')}, indent=2))
        source = """import sys,tarfile
from pathlib import Path
p=Path(JOB)
with tarfile.open(fileobj=sys.stdout.buffer,mode='w|gz',dereference=True) as archive:
    for f in sorted(p.rglob('*')):
        rel=f.relative_to(p)
        if rel.parts[0] in ('trial-Slotted','previous-Slotted'):continue
        if f.is_file() and f.suffix in ('.json','.log','.tsv','.png','.txt'):archive.add(f,arcname=rel.as_posix(),recursive=False)
""".replace('JOB', repr(job))
        output = base / saved['session']
        with tarfile.open(fileobj=io.BytesIO(remote.python(source, 120)), mode='r:gz') as archive:
            for member in archive:
                target = output / member.name
                if not member.isfile() or not target.resolve().is_relative_to(output.resolve()):
                    raise ValueError('Unsafe trial result')
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(archive.extractfile(member).read())
        print('Fetched:', output)
        return
    session = 'slotted-ui-' + time.strftime('%Y%m%d-%H%M%S') + '-' + uuid.uuid4().hex[:6]
    local = base / session
    package(local)
    files = {'frontend': base / 'frontend-candidate', 'device_trial.py': ROOT / 'tools/slotted/device_trial.py',
             'device_install.py': ROOT / 'tools/slotted/device_install.py',
             'slot_theme.py': ROOT / 'tools/slot_theme.py',
             'transition_frontend_trial.py': ROOT / 'tools/tabletop/transition_frontend_trial.py',
             'esdev.py': ROOT / 'tools/dev/esdev.py', 'session_data.py': ROOT / 'tools/dev/session_data.py',
             'frontend_persistence.py': ROOT / 'tools/frontend/persistence.py',
             'payload.tar': local / 'payload.tar', 'manifest.json': local / 'manifest.json'}
    request = dict(session=session, startup=args.startup, files={name: hashlib.sha256(path.read_bytes()).hexdigest() for name, path in files.items()})
    if args.recover_channels_from:request['recoverChannelsFrom']=args.recover_channels_from
    if args.upload_gate:request['uploadGate']=True
    if args.motion:request['motion']=args.motion
    if args.tv:request['tv']=args.tv
    if args.all_models:request['allModels']=True
    if args.asset_pool is not None:request['assetPool']=args.asset_pool=='on'
    if args.home_console:request['homeConsole']=args.home_console
    if args.gpu_budget_mb is not None:request['gpuBudgetMB']=args.gpu_budget_mb
    if args.decode_queue:request['decodeQueue']=args.decode_queue
    if args.decode_budget_mb is not None:request['decodeBudgetMB']=args.decode_budget_mb
    if args.label_cache:request['labelCache']=args.label_cache
    if args.return_models:request['returnModels']=args.return_models
    if args.status_reads:request['statusReads']=args.status_reads
    if args.watcher_probe:request['watcherProbe']=True
    if args.gpu_timing:request['gpuTiming']=True
    if args.frame_idle:request['frameIdle']=args.frame_idle
    if args.pixel_cache:request['pixelCache']=args.pixel_cache
    if args.index_batch is not None:request['indexBatch']=args.index_batch
    if args.scene_direct:request['sceneDirect']=args.scene_direct
    if args.partial_probe:request['partialProbe']=True
    if args.scene_shader:request['sceneShader']=args.scene_shader
    if args.return_upload:request['returnUpload']=args.return_upload
    if args.png_decoder:request['pngDecoder']=args.png_decoder
    if args.font_batch:request['fontBatch']=args.font_batch
    if args.home_prefetch:request['homePrefetch']=args.home_prefetch
    if args.upload_stripes:request['uploadStripes']=args.upload_stripes
    if args.screensaver is not None:request['screensaverMs']=args.screensaver
    if args.style:request['style']=args.style
    if args.color:request['color']=args.color
    (local / 'request.json').write_text(json.dumps(request, indent=2))
    files['request.json'] = local / 'request.json'
    job = '/userdata/system/slot-dev/slotted-trials/' + session
    remote.run(['mkdir', '-p', job])
    for name, path in files.items():
        remote.copy(path, job + '/' + name)
    remote.python("""import subprocess
from pathlib import Path
p=Path(JOB)
with (p/'worker.log').open('wb') as log:
    subprocess.Popen(['python3',str(p/'device_trial.py'),str(p)],stdin=subprocess.DEVNULL,stdout=log,stderr=log,start_new_session=True)
""".replace('JOB', repr(job)))
    (base / 'trial-job.json').write_text(json.dumps(dict(session=session, job=job), indent=2))
    print('Started:', session)


if __name__ == '__main__':
    main()
