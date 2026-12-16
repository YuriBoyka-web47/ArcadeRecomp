# Makes neogeo-launcher/src/cover_names.inc: for each game the launcher knows, the name of its cover (its arcade flyer)
# in the libretro project's MAME thumbnails (Named_Boxarts). Needs that folder's list of names as JSON (the GitHub
# "git trees" answer for the folder), given as the first argument. Only names are kept; no picture is shipped: the
# launcher fetches a game's cover for the player (Settings > Game pictures).
#   python scripts/make_cover_names.py box.json
import io, json, os, re, sys
base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
have = set(t['path'][:-4] for t in json.load(io.open(sys.argv[1], encoding='utf-8'))['tree'] if t['path'].endswith('.png'))
def clean(t): return re.sub(r'[&*/:`<>?\\|"]', '_', t)
by_start = sorted(have)
def find(title):
    t = clean(title)
    if t in have: return t
    c = [n for n in by_start if n.startswith(t + ' (')]
    if c: return sorted(c, key=lambda n: (0 if ('NGM' in n or 'NGH' in n) else 1, len(n), n))[0]
    t2 = re.sub(r'\s*\([^)]*\)$', '', t)          # without "(bootleg)", "(Korean release)"...
    if t2 != t:
        if t2 in have: return t2
        c = [n for n in by_start if n.startswith(t2 + ' (')]
        if c: return sorted(c, key=lambda n: (0 if ('NGM' in n or 'NGH' in n) else 1, len(n), n))[0]
    return None
rows = []
titles = io.open(base + '/neogeo-launcher/src/cart_titles.inc', encoding='utf-8').read()
carts = re.findall(r'\{ "([^"]+)", "([^"]*)", "[^"]*", "[^"]*", "((?:[^"\\]|\\.)*)" \}', titles)
found = {}
for s, parent, title in carts:
    n = find(title.replace('\\"', '"').replace("\\'", "'"))
    if n: found[s] = n
for s, parent, title in carts:
    n = found.get(s) or found.get(parent)
    if n: rows.append((s, n))
neo = len(rows)
games = base + '/cps2recomp/games'
for g in sorted(os.listdir(games)):
    cfg = games + '/' + g + '/game.cfg'
    if not os.path.isfile(cfg): continue
    for line in io.open(cfg, encoding='utf-8', errors='replace'):
        m = re.match(r'\s*cover\s*=\s*(.+?)\s*$', line)
        if m:
            for one in m.group(1).split('||'):
                one = one.strip()
                if one and not one.startswith('http'):
                    rows.append(('cps-' + g, one)); break
            else: continue
            break
out = ['/* Made by scripts/make_cover_names.py: do not edit. { game, its cover\'s name in the libretro MAME thumbnails }.',
       '   Neo Geo sets by their own names, Capcom CPS games as "cps-<game>" (the names cps2recomp\'s game.cfg files give). */']
for k, n in rows: out.append('    { "%s", "%s" },' % (k, n.replace('\\', '\\\\').replace('"', '\\"')))
io.open(base + '/neogeo-launcher/src/cover_names.inc', 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
print('neo geo sets with a cover: %d of %d; cps games: %d' % (neo, len(carts), len(rows) - neo))
