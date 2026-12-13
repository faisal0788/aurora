"""Audit observed host IDs, explicit aliases and compiled geometry routes."""
from pathlib import Path
import re,sys
from collections import defaultdict
groups=defaultdict(set)
roles={}
for line in Path(sys.argv[1]).read_text(errors='replace').splitlines():
    if line.startswith('[model] '):
        _,role,slot,name=line.split()
        if name in roles:raise SystemExit('Repeated type '+name)
        roles[name]=int(role)
        groups[int(slot)].add(name)
if set(roles.values())!=set(range(4)):raise SystemExit('Missing type collection')
entries={}
for src in Path('studio/catalog.inc').read_text().splitlines():
    if src.startswith('#include'):
        file=Path('studio')/src.split('"')[1]
        for name,num in re.findall(r'^AU_MESH\((\w+),\s*(\d+)',file.read_text(),re.M):
            if name in entries or int(num) in entries.values():raise SystemExit('Duplicate model '+name)
            entries[name]=int(num)
aliases=dict(re.findall(r'^AU_ALIAS\((\w+),(\w+)\)',Path('studio/civil_aliases.inc').read_text(),re.M))
for slot,names in groups.items():
    if slot<0:continue
    for n in names:
        if entries.get(aliases.get(n,n))!=slot:raise SystemExit('Unregistered route '+n)
print('# Model register at checkpoint 4\n')
print(f"The observed host registry has {len(roles)} types. {len(roles)-len(groups[-1])} have registered art, including {len(aliases)} explicit aliases. {len(groups[-1])} have no 3D mesh. The compiler carries {len(entries)} models including {len(set(entries)-set(roles))} compatibility IDs absent from this map. A route alone does not prove the game showed that object.\n")
print('## Gaps and reuse\n')
print('The following IDs are omitted. They include internal effects and dummies, invisible light markers, a placeholder and the unresolved CATIME type. CATIME01 and CATIME02 are separate.\n')
print(', '.join(sorted(groups[-1]))+'.\n')
print('Additional mesh IDs outside this registry are '+', '.join(sorted(set(entries)-set(roles)))+'.\n')
print('BLUELAMP, GRENLAMP, PURPLAMP, REDLAMP, TSTLAMP, YELWLAMP and NEGRED share GALITE. CAMSC12A uses CAMSC12. CAGEFGL and CARUFGL share the same cloth shape with distinct colors. Many IDs use common body plans and components. Crew, motion, damage, wall connections, gate and door states and civilian likenesses need individual in-game review.\n')
print('The registry excludes terrain varieties. Tree variants share four meshes. Other scenery may be absent if it has no terrain route, no visible host draw or insufficient native pixels. Dynamic effects such as CMISL, DMISL and V3ROCKET have studio meshes but can use different draw paths. Map-specific or modified rules can fall back to the class in roster.inc. These cases count as gaps.\n')
print('Regenerate with `python3 tests/models.py work/library/log`. Check the GPU inspection contacts with `tests/library.sh`.\n')
for role,title in enumerate(('Ground and naval units','Infantry and wildlife','Buildings and map objects','Aircraft')):
    print('##',title)
    print('\n| GPU slot | Model use | Game type IDs |\n| --- | --- | --- |')
    for slot,routes in sorted(groups.items()):
        names=sorted(n for n in routes if roles[n]==role)
        if not names:continue
        status='Omitted' if slot<0 else 'Shared' if len(routes)>1 else 'Individual'
        print('|',slot if slot>=0 else '—','|',status,'|',', '.join(names),'|')
    if role<3:print()
