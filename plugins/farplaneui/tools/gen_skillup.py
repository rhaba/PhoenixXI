#!/usr/bin/env python3
"""Regenerate assets/skillup.dat (the Skill-up Finder's data) from a Phoenix checkout (phoenixffxi/Phoenix).

Usage: gen_skillup.py PHOENIX_DIR [OUT_FILE]      (OUT_FILE defaults to assets/skillup.dat next to this script)

Reads game facts only, with each module data folder's overlay applied (phoenix_yaml.py):
  data/skills.yaml             each job's rank in each skill, and each rank's cap at each level
  data/enums/skill_type.yaml   skill ids (the order the client keeps your skills in)
  data/zones/*/mobs.yaml       monsters: names, levels, whether they attack on sight or link, where they spawn
  data/zones/*/regions.yaml    the areas they spawn in
  data/zones/*/zone.yaml       zone kinds

Left out: monsters you can't just walk up to (notorious, fished up, called, battlefield, event, scripted, lottery, by moon
phase), Dynamis and instanced zones, and the zones of expansions Phoenix hasn't opened (Wings of the Goddess and later).

Writes (tab separated, read by src/skillup.cpp):
  V  1                                       format version
  C  level  cap of rank 1 .. rank 12         ranks in RANKS order
  R  skill id  rank for job 1 .. job 22      0: the job doesn't have the skill
  Z  zone id
  M  name  min level  max level  flags  spawns  x,y,z;x,y,z..   a monster of the zone above. The client's axes: z is height
     flags: 1 attacks on sight, 2 links, 4 only at night or in the evening, 8 only in some weather or fog
Needs PyYAML. Commit: the one in the generated file's header comment.
"""
import concurrent.futures
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import phoenix_yaml  # noqa: E402
from phoenix_yaml import commit_of, load, merge  # noqa: E402

RANKS = ['a_plus', 'a', 'b_plus', 'b', 'b_minus', 'c_plus', 'c', 'c_minus', 'd', 'e', 'f', 'g']
JOBS = ['war', 'mnk', 'whm', 'blm', 'rdm', 'thf', 'pld', 'drk', 'bst', 'brd', 'rng', 'sam', 'nin', 'drg', 'smn', 'blu',
        'cor', 'pup', 'dnc', 'sch', 'geo', 'run']
AGGRO, LINK, NIGHT, WEATHER = 1, 2, 4, 8
KIND_LEFT_OUT = {'notorious', 'fished', 'called', 'battlefield', 'event', 'unused'}
SPAWN_LEFT_OUT = {'scripted', 'lottery', 'windowed', 'moonphase'}
ZONE_LEFT_OUT = {'dynamis', 'instanced', 'city'}
FIRST_ADOULIN_ZONE = 256
LATER_ZONES = {'walk_of_echoes', 'provenance'}
MAX_POINTS = 6  # shown for one spawn area, however many monsters share it


def zone_open(folder, zone, kinds):
    """Whether the zone is one a Phoenix player can walk into: not a later expansion's, Dynamis or an instance."""
    later = folder.endswith('_s') or folder.startswith('abyssea') or folder in LATER_ZONES or zone >= FIRST_ADOULIN_ZONE
    return not later and not ZONE_LEFT_OUT & set(kinds)


def inside(poly, x, z):
    """Whether (x, z) is in the polygon (even-odd rule)."""
    hit = False
    for i, a in enumerate(poly):
        b = poly[i - 1]
        if (a[2] > z) != (b[2] > z) and x < (b[0] - a[0]) * (z - a[2]) / (b[2] - a[2]) + a[0]:
            hit = not hit
    return hit


def area_points(region, count):
    """Up to `count` points spread over a spawn area, away from its holes: the middle first."""
    poly = region.get('poly') or []
    if not poly:
        return []
    holes = region.get('holes') or []
    xs, zs = [p[0] for p in poly], [p[2] for p in poly]
    steps = 12
    grid = []
    for i in range(steps):
        for j in range(steps):
            x = min(xs) + (max(xs) - min(xs)) * (i + 0.5) / steps
            z = min(zs) + (max(zs) - min(zs)) * (j + 0.5) / steps
            if inside(poly, x, z) and not any(inside(h, x, z) for h in holes):
                grid.append((x, z))
    if not grid:
        grid = [(p[0], p[2]) for p in poly[:1]]

    def far(p, q):
        return (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2

    middle = (sum(xs) / len(xs), sum(zs) / len(zs))
    chosen = [min(grid, key=lambda p: far(p, middle))]
    while len(chosen) < min(count, MAX_POINTS, len(grid)):
        chosen.append(max(grid, key=lambda p: min(far(p, c) for c in chosen)))
    # The area's own height where the point is: its nearest corner's.
    return [(x, min(poly, key=lambda p: far((p[0], p[2]), (x, z)))[1], z) for x, z in chosen]


def joined(ranges):
    """Level ranges of one monster, those that touch or overlap made one: [(1,1),(1,3),(60,62)] -> [(1,3),(60,62)]."""
    out = []
    for lo, hi in sorted(ranges):
        if out and lo <= out[-1][1] + 1:
            out[-1] = (out[-1][0], max(out[-1][1], hi))
        else:
            out.append((lo, hi))
    return out


def zone_monsters(doc, regions):
    """[(name, lo, hi, flags, spawns, points)] for one zone's mobs.yaml."""
    templates = doc.get('templates') or {}
    found = {}
    for _, spawn in sorted((doc.get('spawns') or {}).items()):
        spawn = spawn or {}
        t = templates.get(spawn.get('template'))
        if t is None or KIND_LEFT_OUT & set(t.get('type') or []) or not ('at' in spawn or spawn.get('region') in regions):
            continue
        attributes = merge(t.get('attributes') or {}, spawn.get('attributes') or {})
        when = set((attributes.get('spawn') or {}).get('type') or [])
        level = spawn.get('level') or [0, 0]
        if SPAWN_LEFT_OUT & when or not level[0] or not_open(t):
            continue
        behaviour = attributes.get('behaviors') or {}
        flags = ((AGGRO if behaviour.get('aggressive') else 0) | (LINK if behaviour.get('links') else 0) |
                 (NIGHT if when & {'at_night', 'at_evening'} else 0) | (WEATHER if when & {'weather', 'fog'} else 0))
        # The server's own name for it, as in gen_mobresist.py.
        name = str(spawn.get('script') or spawn['template']).replace('_', ' ').replace('\t', ' ')
        found.setdefault((name, flags), []).append((int(level[0]), int(level[1]), spawn))
    rows = []
    for (name, flags), spawns in found.items():
        for lo, hi in joined([(a, b) for a, b, _ in spawns]):
            mine = [s for a, b, s in spawns if lo <= a and b <= hi]
            areas, points = {}, []
            for s in mine:
                if s.get('region') in regions:
                    areas[s['region']] = areas.get(s['region'], 0) + 1
                else:
                    points.append(s['at'][:3])
            for region, count in sorted(areas.items()):
                points += area_points(regions[region], count)
            # The server's y is height; the client's is z.
            places = sorted({(round(p[0]), round(p[2]), round(p[1])) for p in points})
            rows.append((name, lo, hi, flags, len(mine), places))
    return sorted(rows)


def not_open(template):
    """A monster of an expansion or system Phoenix hasn't opened."""
    return str(template.get('content') or 'none') not in ('none', 'rotz', 'cop', 'toau')


def skill_table(root):
    """(caps by level then rank, ranks by skill id then job), with Phoenix's era ranks over the base ones."""
    doc = load(root / 'data/skills.yaml')
    for data in phoenix_yaml.data_roots(phoenix_yaml.init_entries(root)):
        overlay = root / 'modules' / data / 'skills.yaml'
        if overlay.is_file():
            doc = merge(doc, load(overlay))
    skills = doc['skills']
    ids = load(root / 'data/enums/skill_type.yaml')['values']
    caps = {int(lv): [int(row[r]) for r in RANKS] for lv, row in skills['caps'].items()}
    if sorted(caps) != list(range(1, 100)):
        raise SystemExit('data/skills.yaml: caps should cover levels 1 to 99')
    ranks = {}
    for skill, jobs in skills['ranks'].items():
        unknown = set(jobs) - set(JOBS)
        if unknown:
            raise SystemExit(f'data/skills.yaml: unknown jobs {sorted(unknown)}')
        ranks[int(ids[skill])] = [RANKS.index(jobs[j]) + 1 if j in jobs else 0 for j in JOBS]
    return caps, ranks


def zone_rows(job):
    """zone_monsters for one zone folder; [] for one that isn't open. The kind is read first: a zone's monsters are most
    of the work."""
    root, folder, zone, roots = job
    base = root / 'data/zones' / folder
    if not (base / 'mobs.yaml').exists() or not (base / 'zone.yaml').exists():
        return []
    if not zone_open(folder, zone, load(base / 'zone.yaml').get('type') or []):
        return []
    areas = base / 'regions.yaml'
    regions = (load(areas).get('regions') or {}) if areas.exists() else {}
    return zone_monsters(phoenix_yaml.zone_doc(root, folder, roots), regions)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    root = pathlib.Path(argv[1])
    out = pathlib.Path(argv[2]) if len(argv) > 2 else pathlib.Path(__file__).resolve().parent.parent / 'assets/skillup.dat'
    caps, ranks = skill_table(root)
    lines = [f'# FarplaneUI skill-up data. Generated by tools/gen_skillup.py from Phoenix (GPL-3.0) commit {commit_of(root)}. Do not edit.',
             'V\t1']
    lines += ['C\t' + '\t'.join(map(str, [lv] + caps[lv])) for lv in sorted(caps)]
    lines += ['R\t' + '\t'.join(map(str, [skill] + ranks[skill])) for skill in sorted(ranks)]
    zones = monsters = 0
    roots = phoenix_yaml.data_roots(phoenix_yaml.init_entries(root))
    jobs = [(root, folder, zone, roots) for folder, zone in sorted(phoenix_yaml.zone_ids(root).items(), key=lambda z: z[1])]
    with concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool:
        results = list(pool.map(zone_rows, jobs, chunksize=4))
    for (_, _, zone, _), rows in zip(jobs, results):
        if not rows:
            continue
        zones += 1
        monsters += len(rows)
        lines.append(f'Z\t{zone}')
        for name, lo, hi, flags, spawns, places in rows:
            lines.append(f'M\t{name}\t{lo}\t{hi}\t{flags}\t{spawns}\t' + ';'.join(','.join(map(str, p)) for p in places))
    out.write_bytes(('\n'.join(lines) + '\n').encode('utf-8'))
    print(f'{out}: {zones} zones, {monsters} monsters, {len(ranks)} skills')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
