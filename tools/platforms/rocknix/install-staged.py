"""Install a staged RGDS candidate after stopping essway; requires snapshot helper."""
import hashlib
import json
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tarfile

sys.path.insert(0,'/tmp')
from slotted_session_data import Snapshot


def unpack(source,target):
    target.mkdir(parents=True,exist_ok=True)
    with tarfile.open(source) as archive:
        for member in archive:
            path=(target/member.name).resolve()
            if not path.is_relative_to(target.resolve()) or not (member.isfile() or member.isdir()):
                raise ValueError('Unsafe staged archive entry: '+member.name)
        archive.extractall(target)


def main():
    if subprocess.run(['systemctl','is-active','--quiet','essway']).returncode==0:
        raise RuntimeError('Stop essway before installing')
    root=Path('/storage/.config/slotted')
    profile=json.loads((root/'sessions/rgds-port-20261117-v2/profile.json').read_text())
    name='rgds-portrait-20261117'
    snapshot=Snapshot('/storage',name,**profile,session_path='.config/slotted/sessions')
    report=snapshot.backup() if not (snapshot.directory/'manifest.json').exists() else {'reused':str(snapshot.directory)}
    (snapshot.directory/'profile.json').write_text(json.dumps(profile,indent=2)+'\n')
    runtime=root/'runtime';theme=Path('/storage/.config/emulationstation/themes/Slotted')
    if runtime.exists() or theme.exists():raise RuntimeError('Existing Slotted install needs an owned-file update')
    unpack('/tmp/resources.tar.gz',runtime)
    unpack('/tmp/theme.tar.gz',theme)
    shutil.copy2('/tmp/slotted-rgds-candidate',runtime/'emulationstation')
    (runtime/'emulationstation').chmod(0o755)
    for name in ('start-slotted.sh','stock-frontend.sh','configure.py','display.py'):
        shutil.copy2('/tmp/'+name,runtime/name)
        (runtime/name).chmod(0o755)
    shutil.copy2('/tmp/slotted_session_data.py',runtime/'slotted_session_data.py')
    if Path('/tmp/session.py').exists():shutil.copy2('/tmp/session.py',runtime/'session.py')
    runpy.run_path(str(runtime/'configure.py'),run_name='__main__')
    (root/'diagnostics').touch()
    portrait=json.loads((theme/'_slot/tabletop-rgds/portrait-profile.json').read_text())
    receipt=dict(state='installed-not-started',snapshot=str(snapshot.directory),backup=report,
        binarySha256=hashlib.sha256((runtime/'emulationstation').read_bytes()).hexdigest(),
        display=dict(logicalSize=portrait['logicalSize'],cameraCount=portrait['cameraCount'],physicalSize=[1280,480]),
        firmwareBinaryReplaced=False,firmwareLibrariesBundled=False)
    (root/'install-20261117.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps(receipt,indent=2))


if __name__=='__main__':main()
