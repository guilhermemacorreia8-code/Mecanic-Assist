"""Gera previews/prev_frente.png (3 vistas da frente) e previews/prev_dentro.png (por dentro, com os envelopes das placas).
Uso (de dentro de case/):  python3 tools/preview.py     (~15 s)"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
from PIL import Image
import render as R
import gen_case as g
from gen_case import to_trimesh
body, lid, plate = to_trimesh(g.build_body()), to_trimesh(g.build_lid()), to_trimesh(g.build_plate())
dm = {k: to_trimesh(v) for k, v in g.dummies().items()}
cores = {'tela': (.25, .5, .95), 'dial': (.15, .15, .2), 'k0': (.15, .15, .2), 'esp': (.2, .75, .4), 'ds': (.95, .6, .2), 'mpu': (.7, .35, .9), 'sd': (.95, .85, .2), 'buzzer': (.9, .25, .25)}
col = lambda n: (.5, .5, .5) if ('plug' in n or 'pins' in n) else cores.get(n.split('_')[0], (.6, .6, .6))
mods = [(m, col(k)) for k, m in dm.items() if k != 'tela_traseira']
cb, cl, cp = (.78, .8, .84), (.55, .66, .8), (.95, .95, .4)
def sheet(views, out):
    W = sum(v.width for v in views); H = max(v.height for v in views); s = Image.new('RGB', (W, H), (17, 17, 17)); x = 0
    for v in views: s.paste(v, (x, 0)); x += v.width
    s.save(out)
here = os.path.join(os.path.dirname(__file__), '..', 'previews')
sheet([R.label(R.render([(body, cb)], 0, 0), 'Frente'), R.label(R.render([(body, cb)], 28, 18), 'Frente 3/4 (esq.)'), R.label(R.render([(body, cb)], -30, 14), 'Frente 3/4 (dir.)')], os.path.join(here, 'prev_frente.png'))
sheet([R.label(R.render([(body, cb)] + mods + [(plate, cp)], 180, 0), 'Por dentro'), R.label(R.render([(body, cb)] + mods + [(plate, cp)], 155, 28), 'Por dentro 3/4'),
       R.label(R.render([(lid, cl), (plate, cp)] + [(m, col(k)) for k, m in dm.items() if k.startswith(('esp', 'ds', 'mpu', 'sd'))], 0, 0), 'Tampa por dentro')], os.path.join(here, 'prev_dentro.png'))
print('ok')
