"""Lista superficies em overhang (> ~42 graus) de cada peca na orientacao de impressao.
corpo: frente (z=0) na mesa | tampa: face externa na mesa (gira 180 graus em X) | placa: deitada.
Uso:  python3 tools/overhang.py"""
import os, numpy as np, trimesh, networkx as nx
D = os.path.join(os.path.dirname(__file__), '..', 'stl')
def run(fn, flip, name, thr=-0.74):
    m = trimesh.load(os.path.join(D, fn))
    if flip: m.apply_transform(trimesh.transformations.rotation_matrix(np.pi, [1, 0, 0]))
    m.apply_translation([0, 0, -m.bounds[0][2]])
    n, c, a = m.face_normals, m.triangles_center, m.area_faces
    idx = set(np.where((n[:, 2] < thr) & (c[:, 2] > 0.15))[0]); G = nx.Graph(); G.add_nodes_from(idx)
    for i, j in m.face_adjacency:
        if i in idx and j in idx: G.add_edge(i, j)
    print(f'== {name}: watertight={m.is_watertight} altura={m.bounds[1][2]:.1f} mm | overhang total {a[list(idx)].sum():.1f} mm2')
    for cc in sorted(nx.connected_components(G), key=lambda cc: -a[list(cc)].sum())[:10]:
        cc = list(cc); b = m.triangles[cc].reshape(-1, 3)
        if a[cc].sum() < 1.5: continue
        print(f'  {a[cc].sum():6.1f} mm2 z={b[:,2].min():5.1f}-{b[:,2].max():5.1f} x={b[:,0].min():6.1f}..{b[:,0].max():6.1f} y={b[:,1].min():6.1f}..{b[:,1].max():6.1f}')
run('s30_case_v5_corpo.stl', False, 'corpo (frente na mesa)')
run('s30_case_v5_tampa.stl', True, 'tampa (face externa na mesa)')
run('s30_case_v5_placa_esp32.stl', False, 'placa')
