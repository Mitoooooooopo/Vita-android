import re, glob
db = {}
for f in glob.glob('third_party/vita-headers/db/360/*.yml'):
    for name, nid in re.findall(r'^\s+(\w+):\s*(0x[0-9A-Fa-f]{8})\s*$', open(f).read(), re.M):
        db.setdefault(name, set()).add(int(nid, 16))
for n, line in enumerate(open('src/nidtable.c'), 1):
    m = re.match(r'\s*\{\s*(0x[0-9A-Fa-f]+)\s*,\s*"(\w+)"', line)
    if not m: continue
    nid, name = int(m[1], 16), m[2]
    if nid not in db.get(name, set()):
        good = ', '.join(f'0x{x:08X}' for x in db.get(name, [])) or 'name not found'
        print(f'line {n}: {name} has 0x{nid:08X}, db: {good}')
