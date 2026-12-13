"""Check evidence of executed actions and the loaded simulation timeline."""
from collections import Counter
from pathlib import Path
import re
import sys
from state_diff import frames

def verify(folder):
    expected=None
    for run in ('off','on','control'):
        log=(folder/(run+'.log')).read_text(errors='replace')
        samples=[tuple(map(int,p)) for p in re.findall(r'^\[audit\] frame (\d+) renderer \d, objects \d+, tick (\d+)',log,re.M)]
        script=re.findall(r'^\[audit-input\] (.*)$',log,re.M)
        if not samples or any(t-step!=samples[0][1]-1 for step,t in samples):
            raise SystemExit('Invalid game tick sequence in '+run)
        if len(script)!=5 or [p.split()[0] for p in script]!=['15','46','76','153','188']:
            raise SystemExit('Missing skirmish inputs in '+run)
        if expected is None: expected=samples,script
        elif expected!=(samples,script): raise SystemExit('Different input or game tick sequence in '+run)
        records=frames(folder/(run+'.txt'))
        def objects(step):
            return [r.split() for r in records[step] if r[0].isdigit()]
        mcv=[r for r in objects(60) if 'MCV' in r[1] and r[-1]=='1']
        if len(mcv)!=1: raise SystemExit('No selected MCV in '+run)
        owner=mcv[0][2]
        def field(step):
            return [r for r in objects(step) if r[2]==owner and r[7:10]==['1','1','0']]
        if not any('CNST' in r[1] for r in field(150)) or any('MCV' in r[1] for r in field(150)):
            raise SystemExit('No deployed yard in '+run)
        def group(step):
            return Counter((r[1],*r[3:6]) for r in field(step) if r[-1]=='1')
        start=group(180)
        end=group(240)
        if sum(start.values())<2 or sum(start.values())!=sum(end.values()) or start==end:
            raise SystemExit('No group movement in '+run)
        print(run,'selected MCV, deployed yard, group size',sum(start.values()),'moved',sum((start-end).values()))
if __name__=='__main__':verify(Path(sys.argv[1]))
