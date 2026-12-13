"""The host's selection after an unrotated click must match Ctrl+F7."""
from pathlib import Path
import re, sys
root=Path(sys.argv[1])
log=(root/'log').read_text(errors='replace')
presses=log.split('[same-input] ')[1:]
if len(presses)!=12:raise SystemExit('Missing presses')
def group(name):
    return sorted(re.findall(r'^\[selected\] '+name+r' (\w+)',log,re.M))
for block in presses:
    expected=block.splitlines()[0].split()[-1]
    sent=re.search(r'^\[sent\] (\d+,\d+)',block,re.M)
    if not sent or sent[1]!=expected:raise SystemExit('Wrong coordinate delivered at '+expected)
activated=False
for index in range(5):
    current=presses[index]
    if current.splitlines()[0]!=presses[index+5].splitlines()[0]:raise SystemExit('Unequal physical inputs')
    expected=current.splitlines()[0].split()[-1]
    actual=re.search(r'^\[hit\].*native (\d+,\d+) ',current,re.M)
    if not actual or actual[1]!=expected:raise SystemExit('Remapped click at '+expected)
    a,b=group('a-'+str(index+1)),group('o-'+str(index+1))
    print('Original and 3D selections at',expected,b,a)
    if a!=b: raise SystemExit('Selected different objects')
    activated|=bool(a)
if not activated:raise SystemExit('No positive selection')
if presses[-1].splitlines()[0]!=presses[-2].splitlines()[0]:raise SystemExit('Unequal order clicks')
expected=presses[-1].splitlines()[0].split()[-1]
actual=re.search(r'^\[hit\].*native (\d+,\d+) ',presses[-1],re.M)
if not actual or actual[1]!=expected:raise SystemExit('Remapped order at '+expected)
for mode,name in [('a','aurora'),('o','original')]:
    before,after=group('pre-'+name),group(mode+'-order')
    print('Order',mode,'at',expected,before,after)
    if not before or before!=after: raise SystemExit('Unexpected selection change on order')
