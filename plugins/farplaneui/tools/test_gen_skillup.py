"""
Checks tools/gen_skillup.py: which zones and monsters it leaves out, how it joins levels and spreads points over an area.
No Phoenix checkout needed.

    python tools/test_gen_skillup.py      (ctest runs it as gen_skillup)

Exit 0: every check passed. Exit 1: each failure is printed with what was expected. Exit 77: PyYAML is missing.
"""
import os
import sys

try:
    import yaml  # noqa: F401  (phoenix_yaml needs it)
except ImportError:
    print('SKIP: PyYAML is not installed (pip install pyyaml)')
    sys.exit(77)  # ctest: SKIP_RETURN_CODE

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_skillup as g  # noqa: E402

failures = 0


def check(got, want, what):
    global failures
    if got != want:
        failures += 1
        print(f'FAIL: {what}: expected {want!r}, got {got!r}')


check(g.zone_open('west_ronfaure', 100, ['outdoors']), True, 'an open field zone')
check(g.zone_open('west_ronfaure_s', 81, ['outdoors']), False, 'a Wings of the Goddess zone')
check(g.zone_open('ceizak_battlegrounds', 261, ['outdoors']), False, 'an Adoulin zone')
check(g.zone_open('dynamis_xarcabard', 135, ['dynamis']), False, 'Dynamis')

check(g.joined([(1, 1), (60, 62), (1, 3), (4, 5)]), [(1, 5), (60, 62)], 'levels that touch are joined, others kept apart')

square = [[0, -1, 0], [10, -1, 0], [10, -5, 10], [0, -5, 10]]
points = g.area_points({'poly': square, 'holes': [[[0, 0, 0], [5, 0, 0], [5, 0, 10], [0, 0, 10]]]}, 4)
check(len(points), 4, 'a point for each monster')
check(all(5 < x < 10 and 0 < z < 10 for x, _, z in points), True, 'points are in the area and out of its hole')
check(len(g.area_points({'poly': square}, 50)), g.MAX_POINTS, 'a crowded area is not covered in points')

regions = {'a': {'poly': square}}
templates = {'Black_Wolf': {'attributes': {'behaviors': {'aggressive': True, 'links': True}}},
             'Crab': {'type': ['fished']}, 'Boss': {'type': ['notorious']},
             'Ghost': {'attributes': {'spawn': {'type': ['at_night']}}},
             'Later': {'content': 'wotg'}, 'Pop': {'attributes': {'spawn': {'type': ['scripted']}}}}
spawns = {1: {'template': 'Black_Wolf', 'at': [1.4, -20, 3.6, 0], 'level': [3, 4]},
          2: {'template': 'Black_Wolf', 'region': 'a', 'level': [5, 6]},
          3: {'template': 'Crab', 'at': [1, 1, 1], 'level': [5, 6]}, 4: {'template': 'Boss', 'at': [1, 1, 1], 'level': [5, 6]},
          5: {'template': 'Ghost', 'at': [2, 0, 9], 'level': [7, 7]}, 6: {'template': 'Later', 'at': [1, 1, 1], 'level': [5, 6]},
          7: {'template': 'Pop', 'at': [1, 1, 1], 'level': [5, 6]}, 8: {'template': 'Black_Wolf', 'level': [70, 70]}}
rows = g.zone_monsters({'templates': templates, 'spawns': spawns}, regions)
check([r[:5] for r in rows], [('Black Wolf', 3, 6, g.AGGRO | g.LINK, 2), ('Ghost', 7, 7, g.NIGHT, 1)],
      'only monsters you can walk up to, with their levels joined')
check((1, 4, -20) in rows[0][5], True, "the server's height is the client's z")

print('gen_skillup: ok' if failures == 0 else f'gen_skillup: {failures} failed')
sys.exit(1 if failures else 0)
