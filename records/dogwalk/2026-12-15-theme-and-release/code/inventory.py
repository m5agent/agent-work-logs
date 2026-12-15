"""Inventory of page containers owned by the iPhone app."""
import sys,re
from pathlib import Path
from collections import Counter
root = Path(sys.argv[1])
counts = Counter()
for p in sorted((root/'DogWalk/Views').rglob('*.swift')):
    text=p.read_text()
    assert not re.search(r'^\s*(List|Form)(?:\(| \{)',text,re.M), p
    assert not re.search(r'\.background\(Color\(\.(system|secondarySystem)GroupedBackground',text),p
    hits = Counter(re.findall(r'\b(?:DogWalkForm|DogWalkList|dogWalkCanvas|dogWalkPage)\b',text))
    counts.update(hits)
    print(p.name, ' '.join(f'{k}={v}' for k,v in sorted(hits.items())))
print('Total',dict(counts))
