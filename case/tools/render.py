"""Renderizador ortografico simples (numpy, z-buffer). ATENCAO A MAO DIREITA: olhando a frente do case (de z<0 para +z, y para cima),
o +X do STL aparece a ESQUERDA. Por isso right = -X. (O erro do v3/v4 veio de usar right=+X.)"""
import numpy as np
from PIL import Image, ImageDraw

def rot(az, el):
    a, e = np.radians(az), np.radians(el)
    Ry = np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]])
    Rx = np.array([[1, 0, 0], [0, np.cos(e), -np.sin(e)], [0, np.sin(e), np.cos(e)]])
    return Rx @ Ry

def render(items, az, el, W=440, H=760, ss=2, bg=(17, 17, 17)):
    """items: lista de (trimesh, (r,g,b) 0..1)."""
    R = rot(az, el)
    right, up, fwd = R @ np.array([-1, 0, 0]), R @ np.array([0, 1, 0]), R @ np.array([0, 0, 1])
    allv = np.vstack([m.vertices for m, _ in items]); c = allv.mean(0)
    u = (allv - c) @ right; w = (allv - c) @ up
    scale = 0.92 * min(W*ss/(u.max()-u.min()), H*ss/(w.max()-w.min()))
    zb = np.full((H*ss, W*ss), np.inf); img = np.zeros((H*ss, W*ss, 3)); img[:] = np.array(bg)/255.0
    for m, col in items:
        V = m.vertices - c
        sx = (V @ right)*scale + W*ss/2; sy = H*ss/2 - (V @ up)*scale; dz = V @ fwd
        for i, f in enumerate(m.faces):
            x, y, z = sx[f], sy[f], dz[f]; nrm = m.face_normals[i]
            if nrm @ fwd > 0: nrm = -nrm
            sh = 0.30 + 0.70*max(0.0, (-nrm @ fwd)*0.75 + (nrm @ right)*-0.25 + (nrm @ up)*0.35)
            x0, x1 = int(max(0, np.floor(x.min()))), int(min(W*ss-1, np.ceil(x.max())))
            y0, y1 = int(max(0, np.floor(y.min()))), int(min(H*ss-1, np.ceil(y.max())))
            if x1 < x0 or y1 < y0: continue
            d = (y[1]-y[2])*(x[0]-x[2]) + (x[2]-x[1])*(y[0]-y[2])
            if abs(d) < 1e-9: continue
            xs, ys = np.meshgrid(np.arange(x0, x1+1)+0.5, np.arange(y0, y1+1)+0.5)
            a = ((y[1]-y[2])*(xs-x[2]) + (x[2]-x[1])*(ys-y[2]))/d
            b = ((y[2]-y[0])*(xs-x[2]) + (x[0]-x[2])*(ys-y[2]))/d
            cc = 1 - a - b
            msk = (a >= -1e-6) & (b >= -1e-6) & (cc >= -1e-6)
            if not msk.any(): continue
            zz = a*z[0] + b*z[1] + cc*z[2]; sub = zb[y0:y1+1, x0:x1+1]
            upd = msk & (zz < sub - 1e-6)
            if not upd.any(): continue
            sub[upd] = zz[upd]; img[y0:y1+1, x0:x1+1][upd] = np.array(col)*sh
    return Image.fromarray((np.clip(img, 0, 1)*255).astype(np.uint8)).resize((W, H), Image.LANCZOS)

def label(im, text):
    ImageDraw.Draw(im).text((10, 8), text, fill=(255, 255, 255)); return im
