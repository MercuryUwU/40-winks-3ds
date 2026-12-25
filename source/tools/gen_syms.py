# Generates config/winks.syms.toml for 40 Winks (Piko 2020, NWZ4) from
# spimdisasm's function list and n64sym's libultra/libaudio names.
import csv, re, os
here = os.path.dirname(os.path.abspath(__file__))
TEXT_END = 0x80080390          # rspboot starts here; CPU code ends before it
LIB = (0x80031210, 0x80043A20) # the linked-in libultra / libaudio / libgcc
# n64sym names that are wrong here (short signatures) or belong to labels inside a function
BAD = {'MusFxBankNumberOfEffects', 'MusPtrBankGetCurrent', '__udiv_w_sdiv', 'handle_CpU'}
names = {}
for line in open(f'{here}/n64sym_main.txt'):
    m = re.match(r'.*?([0-9A-Fa-f]{8}) (\S+)', line)
    if not m: continue
    a, n = int(m.group(1), 16), m.group(2)
    if LIB[0] <= a < LIB[1] and '_text_' not in n and n not in BAD:
        names[a] = n
exec(open(f'{here}/fixups.py').read())   # EXTRA_NAMES, SPLITS, DROP
names.update(EXTRA_NAMES)
out, used, starts = [], set(), set()
funcs = [(int(r['address'], 16), int(r['length'], 16)) for r in csv.DictReader(open(f'{here}/main_funcs.csv'))]
funcs = [f for f in funcs if f[0] < TEXT_END]
merged = []
for a, sz in funcs:
    if a in DROP: merged[-1] = (merged[-1][0], a + sz - merged[-1][0])
    else: merged.append((a, sz))
funcs = merged
split = []
for a, sz in funcs:
    cuts = [p for p in SPLITS if a < p < a + sz]
    split += [(x, y - x) for x, y in zip([a] + cuts, cuts + [a + sz])]
out.append('[[section]]\nname = ".main"\nrom = 0x00001000\nvram = 0x80000400\nsize = 0x%X\n\nfunctions = [' % (TEXT_END - 0x80000400))
for a, sz in split:
    n = names.get(a, 'func_%08X' % a)
    if n in used: n = '%s_%08X' % (n, a)
    used.add(n); starts.add(a)
    out.append('    { name = "%s", vram = 0x%08X, size = 0x%X },' % (n, a, sz))
out.append(']\n')
open(f'{here}/../config/winks.syms.toml', 'w').write('\n'.join(out))
print(len(split), 'functions; names not at a function start:', [(hex(a), n) for a, n in sorted(names.items()) if a not in starts])
