"""Run the shared snapshot audit/restore with the recorded ROCKNIX profile."""
import argparse
import json
from pathlib import Path
import subprocess
from slotted_session_data import Snapshot


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=('audit','restore'))
    p.add_argument('--session',default='rgds-portrait-20261117')
    p.add_argument('--runtime',action='store_true')
    args=p.parse_args()
    if args.action=='restore' and subprocess.run(['pidof','emulationstation'],capture_output=True).returncode==0:
        p.error('Stop essway before restore')
    path=Path('/storage/.config/slotted/sessions')/args.session/'profile.json'
    profile=json.loads(path.read_text())
    s=Snapshot('/storage',args.session,**profile,session_path='.config/slotted/sessions')
    report=s.restore(args.runtime) if args.action=='restore' else s.audit(args.runtime)
    print(json.dumps(report,indent=2))
    if args.action=='audit' and any(g['changed'] or g['new'] for g in report.values()):raise SystemExit(1)
