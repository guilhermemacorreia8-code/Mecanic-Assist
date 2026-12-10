"""S30 Dash - case v5 (ESPELHADO em X: dial a direita / K0 a esquerda vistos de frente; furos para hot insert 3,5 x 4,6). Base v4 (SEM SUPORTES): frente plana, calcos a 45 graus, aberturas com topo chanfrado. Base v3: medidas REAIS (paquimetro). Unidades mm.
Sistema: X direita, Y cima (faixa de pinos da tela = topo), Z da frente do motorista (z=0) para tras.
Pecas: corpo (casca frontal), tampa (com pedestal do ESP32, pilares MPU/DS3231/SD), placa de pressao do ESP32.
"""
import numpy as np, trimesh, manifold3d as M
from shapely.geometry import box as sbox

# ------------------------------------------------------------ medidas reais
PCB_W, PCB_L, PCB_T = 43.5, 90.4, 1.5          # modulo tela+dial
GLASS_W, GLASS_L, GLASS_T = 42.2, 59.1, 3.8
DIAL = dict(x=9.75, y=-34.8, knob_d=14.1, top=23.3)    # topo do botao acima da face da PCB
K0 = dict(x=-9.95, y=-34.2, cap_d=5.8, top=11.9)
WIN = dict(cx=0.0, cy=11.5, w=38.6, h=51.0)             # abertura no case (menor que a janela visivel 40x52,1)
SCR_HOLES_X, SCR_HOLES_YT, SCR_HOLES_YB = 18.5, 41.8, -42.2
# ------------------------------------------------------------ estrutura
WALL, FRONT, CLR = 3.0, 2.4, 0.5
XI = PCB_W/2 + CLR                 # 22.25 meia-largura interna
YB = -PCB_L/2 - CLR                # -45.7 fundo interno
CONN = 16.0                        # zona dos conectores Dupont no topo
YT = PCB_L/2 + CONN                # 61.2 topo interno
OX = XI + WALL                     # 25.25
OY0, OY1 = YB - WALL, YT + WALL    # -48.7 / 64.2
R, C = 5.0, 1.6
PAD = 0.0                          # v4: frente plana (v3 usava degrau de 4.0) -> imprime sem suporte
PAD_Y1 = -24.5                     # fim do painel; rampa de 4 mm ate -20.5
ZG = FRONT + 0.2                   # frente do vidro
ZP = ZG + GLASS_T                  # face da PCB da tela (6.4)
ZL = 35.7                          # plano da tampa (face interna)
LID_T = 3.0
# ESP32 (DevKitC, so a placa)
ESP = dict(pcb_y0=-42.5, pcb_len=46.2, w=27.8, z_front=16.6, t=1.6)
ESP['pcb_y1'] = ESP['pcb_y0'] + ESP['pcb_len']          # 3.7
ESP_ZB = ESP['z_front'] + ESP['t']                      # 18.2 verso da PCB
PLATE = dict(y0=-11.0, y1=-1.0, z0=11.0, t=1.6, post_x=18.0, post_y=-6.0)
# modulos (posicoes achadas pela busca de colisao)
DS = dict(cx=-10.5, cy=39.0, L=38.5, W=21.3)           # ZS-042, longo em Y, pinos para -Y
MPU = dict(cx=10.7, cy=25.0, L=19.8, W=15.6)           # longo em X, pinos para +Y
SD = dict(cx=13.0, cy=35.0, w=17.8, h=18.0)            # cartao para +X (parede direita)
BUZ = dict(y=54.0, z=20.0, d=12.0, h=9.5)              # na parede direita
LED = dict(x=-18.0, y=55.0)          # v4: lado esquerdo (liberou o calco do buzzer)

# ------------------------------------------------------------ helpers
def _poly(w, h, r, n=14):
    p = sbox(-w/2 + r, -h/2 + r, w/2 - r, h/2 - r).buffer(r, resolution=n)
    a = np.array(p.exterior.coords)[:-1]
    return np.ascontiguousarray(a[::-1])
def rprism(x0, x1, y0, y1, z0, z1, r):
    return M.Manifold.extrude(M.CrossSection([_poly(x1-x0, y1-y0, r)]), z1-z0).translate(((x0+x1)/2, (y0+y1)/2, z0))
def rtaper(x0, x1, y0, y1, z0, z1, x0b, x1b, y0b, y1b, r):
    w, h = x1-x0, y1-y0
    return M.Manifold.extrude(M.CrossSection([_poly(w, h, r)]), z1-z0, 0, 0.0,
                              ((x1b-x0b)/w, (y1b-y0b)/h)).translate(((x0+x1)/2, (y0+y1)/2, z0))
def box(x0, x1, y0, y1, z0, z1):
    return M.Manifold.cube((x1-x0, y1-y0, z1-z0)).translate((x0, y0, z0))
def cyl(d, z0, z1, x, y, seg=64):
    return M.Manifold.cylinder(z1-z0, d/2, d/2, seg).translate((x, y, z0))
def cylx(d, x0, x1, y, z, seg=40):
    return M.Manifold.cylinder(x1-x0, d/2, d/2, seg).rotate((0, 90, 0)).translate((x0, y, z))
def ring(do, di, z0, z1, x, y):
    return cyl(do, z0, z1, x, y) - cyl(di, z0-0.1, z1+0.1, x, y)
def to_trimesh(m):
    mm = m.to_mesh()
    return trimesh.Trimesh(vertices=np.asarray(mm.vert_properties)[:, :3], faces=np.asarray(mm.tri_verts))

def hull_xz(poly, y0, y1):
    return M.Manifold.hull_points(np.array([(x, y, z) for (x, z) in poly for y in (y0, y1)], dtype=float))
def hull_yz(poly, x0, x1):
    return M.Manifold.hull_points(np.array([(x, y, z) for (y, z) in poly for x in (x0, x1)], dtype=float))

def outline(z0, z1, front_chamfer_at=None, back_chamfer_at=None):
    return rprism(-OX, OX, OY0, OY1, z0, z1, R)

# ------------------------------------------------------------ CORPO
def _build_body():
    # casca externa com chanfro na face frontal (z=0) e painel de comandos avancado
    body = rtaper(-OX+C, OX-C, OY0+C, OY1-C, 0, C, -OX, OX, OY0, OY1, R-C) + rprism(-OX, OX, OY0, OY1, C-0.01, ZL, R)
    # painel de comandos (frente avancada 4 mm) com rampa a 45 graus
    if PAD > 0:
        prof = M.CrossSection([np.array([[-60.0, -PAD], [PAD_Y1, -PAD], [PAD_Y1+PAD, 0.0], [PAD_Y1+PAD, 1.0], [-60.0, 1.0]])])
        ext = M.Manifold.extrude(prof, 2*OX+4)
        pad = ext.transform([[0, 0, 1, -OX-2], [1, 0, 0, 0], [0, 1, 0, 0]])
        padout = rtaper(-OX+C, OX-C, OY0+C, OY1-C, -PAD, -PAD+C, -OX, OX, OY0, OY1, R-C) + rprism(-OX, OX, OY0, OY1, -PAD+C-0.01, 1.0, R)
        body = body + (pad ^ padout)
    # cavidade
    body = body - rprism(-XI, XI, YB, YT, FRONT, ZL+0.1, 2.0)
    # ranhura no topo (lingueta da tampa)
    body = body - box(-12.0, 12.0, YT-0.2, YT+1.5, ZL-2.3, ZL+0.1)
    # --- janela da tela (chanfro) ---
    w, h, bev = WIN['w'], WIN['h'], 1.0
    cx, cy = WIN['cx'], WIN['cy']
    def rect_pts(x0, x1, y0, y1, z):
        return [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]
    pts = (rect_pts(cx-w/2-bev, cx+w/2+bev, cy-h/2-bev, cy+h/2+bev, -0.1) +
           rect_pts(cx-w/2, cx+w/2, cy-h/2, cy+h/2, bev) +
           rect_pts(cx-w/2, cx+w/2, cy-h/2, cy+h/2, FRONT+0.1))
    body = body - M.Manifold.hull_points(np.array(pts, dtype=float))
    fr = 3.2
    fo = (cx-w/2-bev-fr, cx+w/2+bev+fr, cy-h/2-bev-fr, cy+h/2+bev+fr)
    fi = (fo[0]+0.8, fo[1]-0.8, fo[2]+0.8, fo[3]-0.8)
    body = body - (rprism(*fo[:2], *fo[2:], -0.1, 0.5, 3.0) - rprism(*fi[:2], *fi[2:], -0.2, 0.6, 2.4))
    # --- dial: furo grande (o botao entra no poco) e aneis gravados ---
    z0 = -PAD - 0.1
    body = body - cyl(17.5, z0, FRONT+0.1, DIAL['x'], DIAL['y'])
    body = body - ring(23.0, 21.6, z0, -PAD+0.5, DIAL['x'], DIAL['y'])
    # --- K0: furo do botao + bolso quadrado para o corpo da chave ---
    body = body - cyl(7.4, z0, FRONT+0.1, K0['x'], K0['y'])
    body = body - box(K0['x']-6.4, K0['x']+6.4, K0['y']-6.4, K0['y']+6.4, -1.4, FRONT+0.1)
    body = body - ring(11.4, 10.0, z0, -PAD+0.5, K0['x'], K0['y'])
    # --- LED vermelho (furo + suporte) ---
    body = body - cyl(5.2, -0.1, FRONT+0.1, LED['x'], LED['y'])
    # --- abertura USB-C (parede de baixo), alinhada ao ESP32 ---
    zc = ESP['z_front'] - 1.45          # centro do conector
    c = 2.5
    body = body - hull_xz([(-7.0, zc-4.0), (7.0, zc-4.0), (7.0, zc+4.0-c), (7.0-c, zc+4.0), (-7.0+c, zc+4.0), (-7.0, zc+4.0-c)], OY0-0.1, YB+0.1)
    # --- abertura do cartao microSD (parede direita) ---
    sz0, sz1, c = ZL-14-4.2, ZL-14+0.8, 2.5
    body = body - hull_yz([(SD['cy']-7.5, sz0), (SD['cy']+7.5, sz0), (SD['cy']+7.5, sz1-c), (SD['cy']+7.5-c, sz1), (SD['cy']-7.5+c, sz1), (SD['cy']-7.5, sz1-c)], XI-0.2, OX+0.1)
    # --- furos do buzzer (parede direita) ---
    for k in range(7):
        if k == 0: dy, dz = 0.0, 0.0
        else:
            a = (k-1)*np.pi/3; dy, dz = 3.4*np.cos(a), 3.4*np.sin(a)
        body = body - cylx(1.6, XI-0.2, OX+0.1, BUZ['y']+dy, BUZ['z']+dz)
    # ---- acrescimos internos ----
    # pilares da tela (parafuso M2)
    for sx in (-1, 1):
        body = body + cyl(3.4, FRONT-0.1, ZP, sx*SCR_HOLES_X, SCR_HOLES_YT)
        body = body + cyl(5.4, FRONT-0.1, ZP, sx*SCR_HOLES_X, SCR_HOLES_YB)
        body = body - cyl(1.7, FRONT+0.6, ZP+0.1, sx*SCR_HOLES_X, SCR_HOLES_YT)
        body = body - cyl(1.7, FRONT+0.6, ZP+0.1, sx*SCR_HOLES_X, SCR_HOLES_YB)
    # suporte do LED
    body = body + (cyl(8.0, FRONT-0.1, 5.6, LED['x'], LED['y']) - cyl(6.0, FRONT, 5.7, LED['x'], LED['y']))
    # bosses de parafuso da tampa (M2.5), na metade de baixo
    for sx in (-1, 1):
        for by in (YB+3.0, -20.0):
            bx = sx*(XI-3.2)
            yb0 = by-3.5 if by > YB+3.5 else YB-0.6
            body = body + cyl(7.0, 26.0, ZL, bx, by) + box(min(bx, sx*(XI+0.3)), max(bx, sx*(XI+0.3)), yb0, by+3.5, 26.0, ZL)
            body = body - cyl(3.2, ZL-5.6, ZL+0.1, bx, by) - cyl(2.4, 27.0, ZL-5.5, bx, by)   # furo do insert 3,5x4,6 + alivio da ponta do parafuso
            wx = sx*(XI+0.3)
            ftp = [(bx+3.5*np.cos(t), by+3.5*np.sin(t)) for t in np.linspace(0, 2*np.pi, 24, endpoint=False)] + [(bx, yb0), (wx, yb0), (wx, by+3.5), (bx, by+3.5)]
            dmax = max(np.hypot(px_-bx, py_-by) for px_, py_ in ftp) + 0.4
            body = body + M.Manifold.hull_points(np.array([(bx, by, 26.0-dmax)] + [(px_, py_, 26.0) for px_, py_ in ftp], dtype=float))
    # caixa do buzzer (encaixe por atrito, com a face de som contra a parede)
    by0, by1 = BUZ['y']-6.4, BUZ['y']+6.4
    bz0, bz1 = BUZ['z']-6.4, BUZ['z']+6.4
    cc = 3.8
    pocket = hull_yz([(by0, bz0), (by1, bz0), (by1, bz1-cc), (by1-cc, bz1), (by0+cc, bz1), (by0, bz1-cc)], XI-9.7, XI+0.3)
    ty1 = min(by1+1.2, YT+0.1)
    tube = box(XI-9.6, XI+0.2, by0-1.2, ty1, bz0-1.2, bz1+1.2) - pocket
    wedge = hull_xz([(XI-9.6, bz0-1.2), (XI+0.3, bz0-1.2), (XI+0.3, FRONT-0.1), (XI, FRONT-0.1)], by0-1.2, ty1)
    body = body + tube + wedge
    # suporte do microSD no corpo: ledge a 45 graus + 2 batentes laterais (a tampa prende por tras)
    z_sd = ZL - 14.0
    zf = z_sd - 3.4
    yy0, yy1 = SD['cy']-SD['h']/2, SD['cy']+SD['h']/2
    body = body + hull_xz([(XI-3.5, zf), (XI+0.3, zf), (XI+0.3, zf-3.8), (XI, zf-3.8)], yy0-1.3, yy1+1.3)
    body = body + box(XI-3.5, XI+0.3, yy0-1.3, yy0-0.3, zf, z_sd-0.1) + box(XI-3.5, XI+0.3, yy1+0.3, yy1+1.3, zf, z_sd-0.1)
    body = body ^ rprism(-OX, OX, OY0, OY1, -PAD-0.1, ZL, R)       # nada sai do contorno
    return body

# ------------------------------------------------------------ TAMPA (com suportes internos)
def _build_lid():
    zb = ZL + LID_T
    lid = rprism(-OX, OX, OY0, OY1, ZL, zb-C, R) + rtaper(-OX, OX, OY0, OY1, zb-C, zb, -OX+C, OX-C, OY0+C, OY1-C, R-C)
    lip = rprism(-XI+0.25, XI-0.25, YB+0.25, YT-0.25, ZL-2.4, ZL+0.01, 1.75) - rprism(-XI+1.25, XI-1.25, YB+1.25, YT-1.25, ZL-2.5, ZL+0.1, 0.5)
    for sx in (-1, 1):
        lip = lip - box(min(sx*15.4, sx*22.6), max(sx*15.4, sx*22.6), YB-0.3, YB+7.0, ZL-2.5, ZL+0.1)
        lip = lip - box(min(sx*15.4, sx*22.6), max(sx*15.4, sx*22.6), -23.8, -16.2, ZL-2.5, ZL+0.1)
    lid = lid + lip + box(-11.7, 11.7, YT-0.5, YT+1.3, ZL-2.0, ZL+0.01)   # lingueta
    # parafusos da tampa
    for sx in (-1, 1):
        for by in (YB+3.0, -20.0):
            bx = sx*(XI-3.2)
            lid = lid - cyl(2.9, ZL-2.6, zb+0.1, bx, by) - cyl(5.2, zb-1.4, zb+0.1, bx, by)
    # ---- pedestal do ESP32 (trilhos entre as barras de pinos + nervuras) ----
    y0, y1 = ESP['pcb_y0'], ESP['pcb_y1']
    for sx in (-1, 1):
        xa, xb = sorted((sx*7.0, sx*10.8))
        lid = lid + box(xa, xb, y0, y1, ESP_ZB, ZL+0.01)
        # dente de batente na ponta da antena
        lid = lid + box(xa, xb, y1+0.2, y1+1.2, ESP['z_front']+0.4, ZL+0.01)
    for yy in (y0, -31.0, -19.5, -8.0, y1-2.0):
        lid = lid + box(-7.0, 7.0, yy, yy+2.0, ESP_ZB+4.0, ZL+0.01)
    # ---- postes da placa de pressao ----
    for sx in (-1, 1):
        px = sx*PLATE['post_x']
        lid = lid + cyl(7.0, PLATE['z0']+PLATE['t'], ZL+0.01, px, PLATE['post_y'])
        lid = lid - cyl(3.2, PLATE['z0']+PLATE['t']-0.1, PLATE['z0']+PLATE['t']+5.6, px, PLATE['post_y']) - cyl(2.4, PLATE['z0']+PLATE['t']-0.1, PLATE['z0']+PLATE['t']+9.0, px, PLATE['post_y'])
    # ---- DS3231 (ZS-042): pilares de 6 mm, bateria voltada para a tampa ----
    z_ds = ZL - 6.0
    for (px, py) in [(DS['cx']-8.3, DS['cy']-DS['L']/2+8.3), (DS['cx']+8.3, DS['cy']-DS['L']/2+8.3),
                     (DS['cx']-8.15, DS['cy']+DS['L']/2-2.5), (DS['cx']+8.15, DS['cy']+DS['L']/2-2.5)]:
        lid = lid + cyl(5.0, z_ds, ZL+0.01, px, py) - cyl(1.7, z_ds-0.1, z_ds+5.0, px, py)
    # ---- MPU6050: 3 apoios (2 parafusos M2.5 + 1 apoio central) = plano e nivelado ----
    z_mpu = ZL - 2.0
    for dx in (-7.15, 7.15):
        px, py = MPU['cx']+dx, MPU['cy']-MPU['W']/2+2.4
        lid = lid + cyl(6.0, z_mpu, ZL+0.01, px, py) - cyl(2.1, z_mpu-0.1, z_mpu+2.2, px, py)
    lid = lid + box(MPU['cx']-2.5, MPU['cx']+2.5, MPU['cy']-2.5, MPU['cy']+2.5, z_mpu, ZL+0.01)
    # ---- microSD: alma na parede com gancho (prende o modulo por tras; o corpo segura pela frente) ----
    z_sd = ZL - 14.0
    ya, yb_ = SD['cy']-SD['h']/2-0.3, SD['cy']+SD['h']/2+0.3
    z_hook = z_sd + 0.2                                   # face de baixo do gancho
    lid = lid + box(XI-1.1, XI-0.15, ya, yb_, 28.5, ZL+0.01)                      # alma fina (passa ao lado do MPU)
    lid = lid + hull_xz([(XI-1.1, 28.5), (XI-0.15, 28.5), (XI-0.15, 26.75), (XI-2.85, 26.75)], ya, yb_)   # rampa 45 graus
    lid = lid + box(XI-2.85, XI-0.15, ya, yb_, z_hook, 26.76)                      # gancho
    # ---- ventilacao da tampa ----
    for xx in (-3.0, 3.0):
        lid = lid - box(xx-0.8, xx+0.8, -38.0, -6.0, ZL-0.1, zb+0.1)
    for sx in (-1, 1):
        lid = lid - box(sx*15.5-0.8, sx*15.5+0.8, -36.0, -26.0, ZL-0.1, zb+0.1)
    lid = lid - (rprism(-OX+3.5, OX-3.5, OY0+3.5, OY1-3.5, zb-0.5, zb+0.1, R-2.0) - rprism(-OX+4.5, OX-4.5, OY0+4.5, OY1-4.5, zb-0.6, zb+0.2, R-2.5))
    return lid

# ------------------------------------------------------------ PLACA DE PRESSAO
def _build_plate():
    z0, t = PLATE['z0'], PLATE['t']
    y0, y1 = PLATE['y0'], PLATE['y1']
    bar = rprism(-22.0, 22.0, y0, y1, z0, z0+t, 3.0)
    boss = box(-5.0, 5.0, y0+1.0, y1-1.0, z0+t-0.01, ESP_ZB-ESP['t']-2.2)       # toca o topo da lata (2,2 mm)
    pl = bar + boss
    for sx in (-1, 1):
        pl = pl - cyl(2.9, z0-0.1, z0+t+0.1, sx*PLATE['post_x'], PLATE['post_y'])
    return pl

# ------------------------------------------------------------ modelos de conferencia (envelopes das placas)
def _dummies():
    """envelopes das placas (Manifolds) para conferir colisao."""
    d = {}
    d['tela_pcb'] = box(-PCB_W/2, PCB_W/2, -PCB_L/2, PCB_L/2, ZP, ZP+PCB_T)
    d['tela_vidro'] = box(-GLASS_W/2, GLASS_W/2, -19.5, 39.6, ZG, ZP)
    d['tela_traseira'] = box(-PCB_W/2, PCB_W/2, -PCB_L/2, PCB_L/2, ZP+PCB_T, 10.4)
    d['tela_plugs'] = box(-15.2, 15.2, 45.2, 59.2, 5.9, 8.4)
    d['dial_corpo'] = box(DIAL['x']-6.2, DIAL['x']+6.2, DIAL['y']-6.2, DIAL['y']+6.2, ZP-6.5, ZP)
    d['dial_botao'] = cyl(DIAL['knob_d'], ZP-DIAL['top'], ZP-8.0, DIAL['x'], DIAL['y'])
    d['k0_corpo'] = box(K0['x']-6.1, K0['x']+6.1, K0['y']-6.1, K0['y']+6.1, ZP-7.3, ZP)
    d['k0_cap'] = cyl(K0['cap_d'], ZP-K0['top'], ZP-7.3, K0['x'], K0['y'])
    d['esp_pcb'] = box(-13.9, 13.9, ESP['pcb_y0'], ESP['pcb_y1'], ESP['z_front'], ESP_ZB)
    d['esp_usb'] = box(-4.35, 4.35, ESP['pcb_y0']-2.8, ESP['pcb_y0']+4.0, ESP['z_front']-2.9, ESP['z_front'])
    d['esp_botoes'] = box(-9.5, 9.5, ESP['pcb_y0']+2.5, ESP['pcb_y0']+6.5, ESP['z_front']-3.5, ESP['z_front'])
    d['esp_misc'] = box(-13.9, 13.9, ESP['pcb_y0']+6.5, -15.3, ESP['z_front']-2.0, ESP['z_front'])
    d['esp_lata'] = box(-9.0, 9.0, -15.3, ESP['pcb_y1'], ESP['z_front']-2.2, ESP['z_front'])
    d['esp_antena'] = box(-9.0, 9.0, ESP['pcb_y1'], ESP['pcb_y1']+6.5, ESP['z_front']-2.2, ESP['z_front'])
    d['esp_pinsL'] = box(-14.0, -11.4, -42.3, 3.5, ESP_ZB, ESP_ZB+16.5)
    d['esp_pinsR'] = box(11.4, 14.0, -42.3, 3.5, ESP_ZB, ESP_ZB+16.5)
    ds_y0 = DS['cy']-DS['L']/2
    z_ds = ZL-6.0
    d['ds_pcb'] = box(DS['cx']-DS['W']/2, DS['cx']+DS['W']/2, ds_y0, DS['cy']+DS['L']/2, z_ds-1.6, z_ds)
    d['ds_chips'] = box(DS['cx']-DS['W']/2, DS['cx']+DS['W']/2, ds_y0, DS['cy']+DS['L']/2, z_ds-1.6-2.9, z_ds-1.6)
    d['ds_bateria'] = cyl(20.0, z_ds, z_ds+4.8, DS['cx'], DS['cy'])
    d['ds_plug'] = box(DS['cx']-7.6, DS['cx']+7.6, ds_y0-14.0, ds_y0, z_ds-1.9, z_ds+0.6)
    z_m = ZL-2.0
    d['mpu_pcb'] = box(MPU['cx']-MPU['L']/2, MPU['cx']+MPU['L']/2, MPU['cy']-MPU['W']/2, MPU['cy']+MPU['W']/2, z_m-3.2, z_m)
    d['mpu_plug'] = box(MPU['cx']-10.15, MPU['cx']+10.15, MPU['cy']+MPU['W']/2, MPU['cy']+MPU['W']/2+14.0, z_m-3.2, z_m)
    z_s = ZL-14.0
    d['sd_corpo'] = box(SD['cx']-SD['w']/2, SD['cx']+SD['w']/2, SD['cy']-SD['h']/2, SD['cy']+SD['h']/2, z_s-3.4, z_s)
    d['sd_plug'] = box(SD['cx']-SD['w']/2-14.0, SD['cx']-SD['w']/2, SD['cy']-7.6, SD['cy']+7.6, z_s-3.4, z_s)
    d['buzzer'] = cylx(BUZ['d'], XI-BUZ['h']-0.1, XI-0.15, BUZ['y'], BUZ['z'])
    return d

def _mx(m):
    return m.mirror((1, 0, 0))
def build_body():  return _mx(_build_body())
def build_lid():   return _mx(_build_lid())
def build_plate(): return _mx(_build_plate())
def dummies():     return {k: _mx(v) for k, v in _dummies().items()}

if __name__ == '__main__':
    body, lid, plate = build_body(), build_lid(), build_plate()
    tb, tl, tp = to_trimesh(body), to_trimesh(lid), to_trimesh(plate)
    import os; d = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'stl'); tb.export(os.path.join(d, 's30_case_v5_corpo.stl')); tl.export(os.path.join(d, 's30_case_v5_tampa.stl')); tp.export(os.path.join(d, 's30_case_v5_placa_esp32.stl'))
    print('externo: %.1f x %.1f x %.1f mm (L x A x P, sem o botao do dial)' % (2*OX, OY1-OY0, ZL+LID_T+PAD))
    for n, m in (('corpo', tb), ('tampa', tl), ('placa', tp)):
        print(n, 'watertight:', m.is_watertight, 'vol cm3: %.1f' % (m.volume/1000))
