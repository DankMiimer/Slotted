"""Summarize immutable RGDS frame/stream captures, including the input before a transition."""
import argparse
import csv
import json
from pathlib import Path
import statistics


def stats(values):
    v=sorted(values)
    if not v:return {}
    return dict(count=len(v),median=round(statistics.median(v),3),
                p95=round(v[int((len(v)-1)*.95)],3),max=round(v[-1],3))


def measure(folder):
    folder=Path(folder)
    stream=list(csv.reader((folder/'stream.tsv').open(),delimiter='\t'))
    frames=list(csv.DictReader((folder/'room.tsv').open(),delimiter='\t'))
    # Game return creates a new native stream with its own sequence numbers.
    # Start a new record on every request, even when an earlier stream reused that ID.
    pending,records={},[]
    for row in stream:
        if len(row)<4 or row[1] not in ('request','ready','settled'):continue
        tick,event,sequence,key=int(row[0]),row[1],row[2],row[3]
        if event=='request':
            record=dict(sequence=sequence,key=key,request=tick)
            records.append(record);pending[sequence]=record
        elif sequence in pending:
            record=pending[sequence];record[event]=tick
            if event=='ready':record['detail']=row[5] if len(row)>5 else ''
    results=[]
    for record in records:
        if 'settled' not in record:continue
        selected=[f for f in frames if record['request']-1000<=float(f['ticks'])<=record['settled']+500]
        gaps=[float(b['monotonic_ms'])-float(a['monotonic_ms']) for a,b in zip(selected,selected[1:])]
        results.append(dict(**record,requestToReadyMs=record.get('ready',record['request'])-record['request'],
                            frameGapMsIncludingInput=stats(gaps)))
    return dict(transitions=results,frameWindow='request - 1000ms through settled + 500ms',
                timingUnit='ms',scenePreparationIsNotFrameLatency=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('folder',type=Path)
    args=parser.parse_args();report=measure(args.folder)
    (args.folder/'timing.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
