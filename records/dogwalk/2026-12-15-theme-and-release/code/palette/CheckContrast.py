import csv,sys
from pathlib import Path
data = list(csv.DictReader(Path(sys.argv[1]).open()))
assert len(data)==72 and len({(r['preset'],r['input'],r['system']) for r in data})==72
for column in ['titleOnCard','titleOnCanvas','captionOnCard','captionOnCanvas','buttonOnAccent','accentOnCard']:
    minimum=min(float(r[column]) for r in data)
    print(f"{column} minimum {minimum:.2f}, below 4.5: {sum(float(r[column])<4.5 for r in data)}")
    if column != 'accentOnCard':
        assert minimum>=4.5
assert all(r['selected']=='dark' for r in data if r['input']=='original' and r['preset']=='ultraNight')
