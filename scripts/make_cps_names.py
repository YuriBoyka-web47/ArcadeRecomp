# Makes neogeo-launcher/src/cps_names.inc: for each CPS game cps2recomp knows, its program's name, the arcade ROM set it
# is made from (and that set's parent), its title, and the checksums of the set's program files, by which the launcher
# tells whether a ZIP holds the right version. Names and checksums only, read from cps2recomp's game.cfg files.
#   python scripts/make_cps_names.py
import io, os, re
base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
games = base + '/cps2recomp/games'
out = ["/* Made by scripts/make_cps_names.py: do not edit. { program, ROM set, its parent, title, checksums of its program files } */"]
n = 0
for g in sorted(os.listdir(games)):
    cfg = games + '/' + g + '/game.cfg'
    if not os.path.isfile(cfg): continue
    v = {}
    for line in io.open(cfg, encoding='utf-8', errors='replace'):
        m = re.match(r'\s*(name|rom_set|rom_parent|program)\s*=\s*(.*?)\s*$', line)
        if m and m.group(1) not in v: v[m.group(1)] = m.group(2)
    if not v.get('rom_set'): continue
    crcs = re.findall(r':([0-9a-fA-F]{8})\b', v.get('program', ''))
    out.append('    { "%s", "%s", "%s", "%s", "%s" },' % (g, v['rom_set'], v.get('rom_parent', ''), v['name'].replace('"', '\\"'), ' '.join(c.lower() for c in crcs)))
    n += 1
io.open(base + '/neogeo-launcher/src/cps_names.inc', 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print(n, 'games')
