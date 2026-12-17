"""One physical click must select the same distant yard after a view change."""
import re
import sys
from pathlib import Path

text = (Path(sys.argv[1])/'log').read_text(errors='replace')
section = text.split('!wide ',1)[-1].split('!chosen ',1)[0]
targets = re.findall(r'^\[orbit-click\] (\w+)', section, re.M)
assert len(targets) == 1, targets
assert section.count('[view-sync]') == 1
assert re.findall(r'^\[field-click\] (\w+)', section, re.M) == targets
assert '[selected] chosen '+targets[0] in text
assert '[selected] wide '+targets[0] not in text
print('Single click on a distant construction yard passed')
