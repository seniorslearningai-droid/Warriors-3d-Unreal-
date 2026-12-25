"""Turns a layout saved from the web game (level1.json) into GoldpeltLevelOne.h."""
import json, sys, os
src, out = sys.argv[1], sys.argv[2]
d = json.load(open(src)); f = lambda v: ('%.3f' % v).rstrip('0').rstrip('.') if v else '0'
def num(v):
    s = f(v)
    return s if s != '-0' else '0'
b = lambda v: 'true' if v else 'false'
L = ['// Made by Tests/make_level.py from the web game. Do not edit by hand.', '#pragma once', '', 'namespace Goldpelt', '{',
 'struct SolidRow { bool Box; float X, Z, HX, HZ, R, Top, H; bool Climb; float ClimbMin, ClimbMax, Bounce; bool Drop; int Move; float Reach, Speed; };', 'static const SolidRow SolidRows[] = {']
for s in d['solids']:
    box = s['k'] == 'box'; c = s.get('climb') or [0, 0]
    L.append('\t{ %s }, ' % ', '.join([b(box), num(s.get('x0', s['x'])), num(s['z']), num(s.get('hx', 0)), num(s.get('hz', 0)), num(s.get('r', 0)), num(s.get('y0', s['top'])), num(s['h']), b(s.get('climb')), num(c[0]), num(c[1]), num(s.get('bounce', 0)), b(s.get('drop')), {'': '0', 'x': '1', 'y': '2'}[s.get('move', '')], num(s.get('a', 0)), num(s.get('w', 0))]))
L += ['};', 'struct FoeRow { bool Spiky; float X, Y, Z, Range; };', 'static const FoeRow FoeRows[] = {']
L += ['\t{ %s, %s },' % (b(k == 'thorn'), ', '.join(map(num, r))) for k, *r in d['foes']]
for name, key in (('Feather', 'feathers'), ('Fly', 'flies'), ('Coin', 'coins')):
    L += ['};'] + (['struct PointRow { float X, Y, Z; };'] if name == 'Feather' else []) + ['static const PointRow %sRows[] = {' % name] + ['\t{ %s },' % ', '.join(map(num, p)) for p in d[key]]
L += ['};', 'struct ThornRow { float X, Y, Z, R; };', 'static const ThornRow ThornRows[] = { { -3.2, 8, -86, 1.5 }, { 3.6, 8, -89, 1.5 } };', 'static const PointRow CheckpointRows[] = { { 5, 1, -50 }, { 4.5, 8, -79 }, { 4, 13, -156 } };']
kinds = {'BufferGeometry/240': 0, 'BufferGeometry/540': 0, 'IcosahedronGeometry/240': 0, 'BufferGeometry/120': 1, 'BufferGeometry/21': 2, 'BufferGeometry/33': 2, 'BufferGeometry/54': 2}
half = {'BufferGeometry/21': 1, 'BufferGeometry/33': 1}
cols = sorted({a[-1] for a in d['scenery'] if a[0] in kinds})
L += ['// Scenery. Shape: 0 ball, 1 cylinder, 2 cone (3 cone standing on its base). Colours are linear.', 'struct ColourRow { float R, G, B; };', 'static const ColourRow SceneryColours[] = {'] + ['\t{ %s },' % ', '.join(num(int(c[i:i+2], 16) / 255) for i in (1, 3, 5)) for c in cols]
L += ['};', 'struct SceneryRow { int Shape, Colour; float X, Y, Z, QX, QY, QZ, QW, SX, SY, SZ; };', 'static const SceneryRow SceneryRows[] = {']
for a in d['scenery']:
    if a[0] in kinds: L.append('\t{ %d, %d, %s },' % (3 if a[0] in half else kinds[a[0]], cols.index(a[-1]), ', '.join(map(num, a[1:11]))))
L += ['};', '}', '']
import re
t = '\n'.join(L)
# float literals need a decimal point before the f suffix
t = '\n'.join(re.sub(r'(?<![\w.])(-?\d+\.\d+)(?![\w.])', r'\1f', l) if l.startswith('\t') or 'Rows[] = { {' in l else l for l in t.split('\n'))
open(out, 'w', newline='\n').write(t); print(len(d['solids']), 'solids', len(d['scenery']), 'scenery', len(cols), 'colours')
