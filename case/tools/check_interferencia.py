"""Confere colisao entre os envelopes das placas (dummies) e as pecas impressas, e a folga < 0,3 mm.
Uso (de dentro de case/):  python3 tools/check_interferencia.py"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import numpy as np, manifold3d as M
import gen_case as g

def vol(m):
    return m.volume() if hasattr(m, 'volume') else abs(g.to_trimesh(m).volume)

def grow(m, d):  # dilata por d mm (aprox.: uniao de 6 deslocamentos)
    out = m
    for v in ((d,0,0),(-d,0,0),(0,d,0),(0,-d,0),(0,0,d),(0,0,-d)):
        out = out + m.translate(v)
    return out

parts = {'corpo': g.build_body(), 'tampa': g.build_lid(), 'placa': g.build_plate()}
dm = {k: v for k, v in g.dummies().items() if k != 'tela_traseira'}
print('interferencias (> 0.5 mm3):')
n = 0
for dn, d in dm.items():
    for pn, p in parts.items():
        v = vol(d ^ p)
        if v > 0.5: print(f'   {dn:14s} x {pn:6s} {v:7.1f} mm3'); n += 1
if not n: print('   nenhuma')
print('pecas entre si:')
for a, b in (('corpo','tampa'),('corpo','placa'),('placa','tampa')):
    print(f'   {a} x {b}: {vol(parts[a] ^ parts[b]):.1f} mm3')
print('folga < 0,3 mm (contatos; so os intencionais devem aparecer):')
for dn, d in dm.items():
    dg = grow(d, 0.3)
    for pn, p in parts.items():
        v = vol(dg ^ p)
        if v > 0.5: print(f'   {dn:14s} x {pn:6s} {v:7.1f} mm3')
