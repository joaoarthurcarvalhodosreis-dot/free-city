#!/usr/bin/env python3
"""Converte o Downtown City MegaKit (Quaternius, CC0) em src/facades_data.h.

Uso:  python3 tools/bake_facades.py <pasta_do_kit> [src/facades_data.h]
      (a pasta do kit e a que tem "Exports/" e "Textures/")

Cada fachada e fotografada de frente (ortografica) a partir dos
proprios modelos do pacote, com as texturas do pacote, luz, sombra
projetada e oclusao, e vira textura de 8 bits com paleta. O jogo
desenha essas texturas em poucos quads por predio.
Requer numpy, Pillow e opencv-python.
"""
import json
import os
import sys
import zlib

import cv2
import numpy as np
from PIL import Image

# ------------------------------------------------------------ glTF
CT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16,
      5125: np.uint32, 5126: np.float32}
NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def qmat(q):
    x, y, z, w = q
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


class Kit:
    def __init__(self, root):
        self.gd = os.path.join(root, "Exports", "glTF (Godot)")
        self.td = os.path.join(root, "Textures")
        self._tex = {}
        self._mdl = {}

    def tex(self, name, size=512):
        key = (name, size)
        if key not in self._tex:
            path = os.path.join(self.gd, name)
            if not os.path.exists(path):
                path = os.path.join(self.td, name)
            im = Image.open(path).convert("RGBA").resize((size, size),
                                                         Image.LANCZOS)
            self._tex[key] = np.asarray(im, np.float32) / 255.0
        return self._tex[key]

    def orm(self, base_name, size=512):
        name = base_name.replace("_BaseColor", "_ORM")
        if name == base_name:
            return None
        for d in (self.gd, self.td):
            if os.path.exists(os.path.join(d, name)):
                return self.tex(name, size)
        return None

    def model(self, name):
        if name in self._mdl:
            return self._mdl[name]
        path = os.path.join(self.gd, name + ".gltf")
        g = json.load(open(path))
        bufs = [open(os.path.join(self.gd, b["uri"]), "rb").read()
                for b in g["buffers"]]

        def acc(i):
            a = g["accessors"][i]
            bv = g["bufferViews"][a["bufferView"]]
            off = bv.get("byteOffset", 0) + a.get("byteOffset", 0)
            n, t = NC[a["type"]], CT[a["componentType"]]
            stride = bv.get("byteStride", 0)
            raw = bufs[bv["buffer"]]
            if stride and stride != np.dtype(t).itemsize * n:
                return np.stack([np.frombuffer(raw, t, n, off + k * stride)
                                 for k in range(a["count"])])
            return np.frombuffer(raw, t, a["count"] * n, off).reshape(
                a["count"], n)

        mats = []
        for m in g.get("materials", []):
            pbr = m.get("pbrMetallicRoughness", {})
            tex = None
            if "baseColorTexture" in pbr:
                ti = pbr["baseColorTexture"]["index"]
                tex = g["images"][g["textures"][ti]["source"]].get("uri")
            mats.append(dict(name=m.get("name", ""), tex=tex,
                             factor=pbr.get("baseColorFactor", [1, 1, 1, 1]),
                             alpha=m.get("alphaMode", "OPAQUE")))
        P, UV, M = [], [], []

        def walk(ni, rot, pos):
            nd = g["nodes"][ni]
            if "matrix" in nd:
                mm = np.array(nd["matrix"]).reshape(4, 4).T
                r, t = mm[:3, :3], mm[:3, 3]
            else:
                r = qmat(nd.get("rotation", [0, 0, 0, 1])) * np.array(
                    nd.get("scale", [1, 1, 1]))
                t = np.array(nd.get("translation", [0, 0, 0]))
            r2, t2 = rot @ r, rot @ t + pos
            if "mesh" in nd:
                for p in g["meshes"][nd["mesh"]]["primitives"]:
                    v = acc(p["attributes"]["POSITION"]).astype(np.float64)
                    v = v @ r2.T + t2
                    if "TEXCOORD_0" in p["attributes"]:
                        uv = acc(p["attributes"]["TEXCOORD_0"]).astype(
                            np.float64)
                    else:
                        uv = np.zeros((len(v), 2))
                    if "indices" in p:
                        idx = acc(p["indices"]).reshape(-1).astype(np.int64)
                    else:
                        idx = np.arange(len(v))
                    idx = idx.reshape(-1, 3)
                    P.append(v[idx])
                    UV.append(uv[idx])
                    M.append(np.full(len(idx), p.get("material", 0)))
            for c in nd.get("children", []):
                walk(c, r2, t2)

        for n in g["scenes"][g.get("scene", 0)]["nodes"]:
            walk(n, np.eye(3), np.zeros(3))
        self._mdl[name] = dict(P=np.concatenate(P), UV=np.concatenate(UV),
                               M=np.concatenate(M), mats=mats)
        return self._mdl[name]


# ------------------------------------------------------------ render
VIEWS = {
    "front": (np.array([1, 0, 0.]), np.array([0, 1, 0.]),
              np.array([0, 0, -1.])),
    "top": (np.array([1, 0, 0.]), np.array([0, 0, -1.]),
            np.array([0, -1, 0.])),
}


def is_window(name):
    return name.startswith("MI_Glass") or name.startswith("MI_FakeInterior")


def render(kit, insts, u0, u1, v0, v1, w, h, view="front", ss=3, margin=0.6):
    """Fotografa a janela [u0,u1]x[v0,v1] (m) em w*h px (supersample ss)."""
    R, U, F = VIEWS[view]
    ppx = w * ss / (u1 - u0)
    ppy = h * ss / (v1 - v0)
    mx, my = int(round(margin * ppx)), int(round(margin * ppy))
    W, H = w * ss + 2 * mx, h * ss + 2 * my
    ou, ov = u0 - mx / ppx, v1 + my / ppy
    col = np.zeros((H, W, 3), np.float32)
    dep = np.full((H, W), 1e9, np.float32)
    nrm = np.zeros((H, W, 3), np.float32)
    win = np.zeros((H, W), bool)
    cov = np.zeros((H, W), bool)
    for inst in insts:
        name, off = inst[0], inst[1]
        mul = np.array(inst[2] if len(inst) > 2 else (1, 1, 1), np.float32)
        m = kit.model(name)
        P = m["P"] + np.asarray(off, float)
        X = (P @ R - ou) * ppx
        Y = (ov - P @ U) * ppy
        Z = P @ F
        n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
        ln = np.linalg.norm(n, axis=1)
        n = n / np.maximum(ln, 1e-12)[:, None]
        keep = ((ln > 1e-12) & (n @ F <= 0.05) & (X.max(1) > 0) &
                (X.min(1) < W) & (Y.max(1) > 0) & (Y.min(1) < H))
        for i in np.nonzero(keep)[0]:
            mat = m["mats"][m["M"][i]]
            x, y, z = X[i], Y[i], Z[i]
            bx0 = max(int(np.floor(x.min())), 0)
            bx1 = min(int(np.ceil(x.max())) + 1, W)
            by0 = max(int(np.floor(y.min())), 0)
            by1 = min(int(np.ceil(y.max())) + 1, H)
            if bx0 >= bx1 or by0 >= by1:
                continue
            d = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(d) < 1e-9:
                continue
            gx = np.arange(bx0, bx1) + 0.5
            gy = (np.arange(by0, by1) + 0.5)[:, None]
            l0 = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / d
            l1 = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / d
            l2 = 1 - l0 - l1
            inside = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6)
            if not inside.any():
                continue
            zz = l0 * z[0] + l1 * z[1] + l2 * z[2]
            sub = dep[by0:by1, bx0:bx1]
            upd = inside & (zz < sub - 1e-5)
            if not upd.any():
                continue
            glassy = is_window(mat["name"])
            if mat["tex"] and not glassy:
                T = kit.tex(mat["tex"])
                S = T.shape[0]
                uv = m["UV"][i]
                uu = l0 * uv[0, 0] + l1 * uv[1, 0] + l2 * uv[2, 0]
                vv = l0 * uv[0, 1] + l1 * uv[1, 1] + l2 * uv[2, 1]
                tx = np.floor((uu % 1) * S).astype(int) % S
                ty = np.floor((vv % 1) * S).astype(int) % S
                c = T[ty, tx, :3] * np.array(mat["factor"][:3], np.float32)
                if mat["alpha"] != "OPAQUE":
                    upd = upd & (T[ty, tx, 3] > 0.5)
                    if not upd.any():
                        continue
                orm = kit.orm(mat["tex"])
                if orm is not None:
                    c = c * (0.40 + 0.60 * orm[ty, tx, 0])[..., None]
            else:
                c = np.broadcast_to(np.array(mat["factor"][:3], np.float32),
                                    upd.shape + (3,))
            c = c * mul
            sub[upd] = zz[upd]
            col[by0:by1, bx0:bx1][upd] = c[upd]
            nrm[by0:by1, bx0:bx1][upd] = n[i]
            win[by0:by1, bx0:bx1][upd] = glassy
            cov[by0:by1, bx0:bx1][upd] = True
    return dict(col=col, dep=dep, nrm=nrm, win=win, cov=cov, ppx=ppx,
                ppy=ppy, mx=mx, my=my, R=R, U=U, F=F)


def light(b):
    """Fator de luz por pixel: direcional + sombra projetada + oclusao."""
    R, U, F = b["R"], b["U"], b["F"]
    L = np.array([-0.35, 0.60, 0.72])
    L /= np.linalg.norm(L)
    nv = np.stack([b["nrm"] @ R, b["nrm"] @ U, -(b["nrm"] @ F)], -1)
    diff = np.clip(nv @ L, 0, 1)
    s = (0.50 + 0.55 * diff) / (0.50 + 0.55 * L[2])
    zfar = b["dep"][b["cov"]].max() if b["cov"].any() else 0.0
    hgt = -np.where(b["cov"], b["dep"], zfar).astype(np.float32)
    ppx, ppy = b["ppx"], b["ppy"]
    steps, dt = 36, 0.025
    pad = int(steps * dt * max(ppx, ppy)) + 2
    hp = np.pad(hgt, pad, mode="edge")
    H, W = hgt.shape
    occ = np.zeros((H, W), bool)
    for k in range(1, steps + 1):
        t = k * dt
        dx = int(round(L[0] * t * ppx))
        dy = int(round(-L[1] * t * ppy))
        samp = hp[pad + dy:pad + dy + H, pad + dx:pad + dx + W]
        occ |= samp > hgt + t * L[2] + 0.015
    s = np.where(occ, s * 0.66, s)
    blur = cv2.GaussianBlur(hgt, (0, 0), sigmaX=0.11 * ppx,
                            sigmaY=0.11 * ppy)
    ao = np.clip(1.0 - np.clip(blur - hgt - 0.008, 0, None) * 2.4, 0.60, 1)
    return (s * ao).astype(np.float32), occ


CURTAIN_TINTS = [(0.80, 0.70, 0.54), (0.58, 0.24, 0.20), (0.36, 0.47, 0.38),
                 (0.86, 0.85, 0.80), (0.34, 0.40, 0.56), (0.70, 0.52, 0.30)]


def glass_image(kit, win, rng, shop=False):
    """Interior falso: reflexo do ceu, cortinas e persianas por janela."""
    H, W = win.shape
    out = np.zeros((H, W, 3), np.float32)
    if not win.any():
        return out
    k = max(3, W // 48)
    merged = cv2.dilate(win.astype(np.uint8), np.ones((k, k), np.uint8))
    n, lab, stats, _ = cv2.connectedComponentsWithStats(merged, 8)
    curtains = kit.tex("T_Curtains.png", 1024)
    crops = [curtains[0:512, 0:512], curtains[0:512, 512:1024],
             curtains[512:1024, 0:512]]
    for c in range(1, n):
        x, y, w, h = stats[c, :4]
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
        fx, fy = xx / max(w - 1, 1), yy / max(h - 1, 1)
        top = np.array([0.27, 0.35, 0.47], np.float32)
        bot = np.array([0.065, 0.075, 0.098], np.float32)
        t = np.clip(fy * 1.5, 0, 1)[..., None]
        img = top * (1 - t) + bot * t
        if shop:
            shelf = ((yy.astype(int) // max(1, h // 6)) % 2 == 0) & (fy > 0.55)
            img[shelf] = img[shelf] * 0.6 + np.array([0.20, 0.15, 0.10]) * 0.4
        kind = rng.integers(0, 4) if not shop else 0
        tint = np.array(CURTAIN_TINTS[rng.integers(0, len(CURTAIN_TINTS))],
                        np.float32)
        if kind == 1:  # cortinas do pacote (T_Curtains)
            cur = crops[rng.integers(0, len(crops))]
            cur = cv2.resize(cur, (w, h), interpolation=cv2.INTER_AREA)
            a = (cur[..., 3] > 0.4)
            lum = cur[..., :3].mean(-1, keepdims=True)
            img = np.where(a[..., None], tint * (0.35 + 1.6 * lum), img)
        elif kind == 2:  # persiana parcial
            drop = rng.uniform(0.3, 0.75)
            sl = max(2, h // 14)
            m = (fy < drop)
            stripes = np.where(((yy.astype(int) // sl) % 2 == 0), 0.95, 0.70)
            img = np.where(m[..., None], tint * stripes[..., None] * 0.85, img)
        band = np.exp(-(((fx * 0.6 + fy) - 0.55) / 0.13) ** 2)[..., None]
        img = img + band * np.array([0.065, 0.08, 0.10], np.float32)
        sel = (lab[y:y + h, x:x + w] == c) & win[y:y + h, x:x + w]
        out[y:y + h, x:x + w][sel] = img[sel]
    return out


def downsample(img, glass, h, w):
    """Media por bloco separando vidro de parede."""
    H, W = glass.shape
    sy, sx = H // h, W // w
    ib = img.reshape(h, sy, w, sx, 3)
    gb = glass.reshape(h, sy, w, sx, 1).astype(np.float32)
    ng = gb.sum((1, 3))
    nw = sy * sx - ng
    g = (ib * gb).sum((1, 3)) / np.maximum(ng, 1)
    wl = (ib * (1 - gb)).sum((1, 3)) / np.maximum(nw, 1)
    isg = ng[..., 0] * 2 >= sy * sx
    return np.where(isg[..., None], g, wl).astype(np.float32), isg


def bake_cell(kit, insts, u0, u1, v0, v1, w, h, seed, shop=False,
              backdrop=(0.07, 0.07, 0.08), margin=0.6, post=None):
    b = render(kit, insts, u0, u1, v0, v1, w, h, ss=3, margin=margin)
    s, occ = light(b)
    rng = np.random.default_rng(seed)
    col = b["col"] * s[..., None]
    g = glass_image(kit, b["win"], rng, shop=shop)
    gs = np.where(occ, 0.70, 1.0)[..., None]
    col = np.where(b["win"][..., None], g * gs, col)
    col = np.where(b["cov"][..., None], col, np.array(backdrop, np.float32))
    mx, my = b["mx"], b["my"]
    col = col[my:my + h * 3, mx:mx + w * 3]
    win = b["win"][my:my + h * 3, mx:mx + w * 3]
    rgb, glass = downsample(col, win, h, w)
    rgb = np.clip(rgb * 1.16, 0, 1)  # compensa a luz do jogo
    # tira o granulado fino (pisca quando a camera anda) sem borrar
    rgb = cv2.bilateralFilter(rgb.astype(np.float32), 5, 0.07, 1.3)
    if post:
        rgb = post(rgb, glass)
    return rgb, glass


def tile(cells):
    """cells[linha][coluna] -> (rgb, glass) unico; linha 0 = topo."""
    rgb = np.concatenate([np.concatenate([c[0] for c in row], 1)
                          for row in cells], 0)
    gl = np.concatenate([np.concatenate([c[1] for c in row], 1)
                         for row in cells], 0)
    return rgb, gl


# ------------------------------------------------------------ estilos
WOOD = (1.30, 0.74, 0.44)  # porta de madeira (tom do batente do pacote)


def b_cells(kit, model, x0, x1, ys, w, h, seed, cols=1, shop=False, door=None):
    """Celulas recortadas de um predio pronto. ys = pisos, topo primeiro.
    door = (modelo_da_porta, x_centro, y_base)."""
    insts = [(model, (0, 0, 0))]
    if door:
        insts.append((door[0], (door[1] + 0.5, door[2], -0.12), WOOD))
    rows = []
    for r, (ya, yb) in enumerate(ys):
        rows.append([bake_cell(kit, insts, x0, x1, ya, yb, w,
                               h, seed * 31 + r * 7 + c, shop=shop)
                     for c in range(cols)])
    return rows


def grid_insts(pieces, bay=4.0, fh=3.0):
    """Repete um modulo de fachada 4x3 m numa grade 4x3 p/ a sombra casar."""
    out = []
    for bx in range(-1, 3):
        for by in range(-1, 2):
            for name, x, y, z in pieces:
                out.append((name, (bx * bay + x, by * fh + y, z)))
    return out


def m_cells(kit, pieces, seed, rows=1, cols=1, w=128, h=128, hgt=3.0,
            u0=0.0, u1=4.0, shop=False):
    insts = grid_insts(pieces)
    return [[bake_cell(kit, insts, u0, u1, 0.0, hgt, w, h,
                       seed * 37 + r * 11 + c, shop=shop)
             for c in range(cols)] for r in range(rows)]


def ground_modular(kit, pieces, seed, height=4.5):
    """Terreo de 8 x 4,5 m montado com pecas do pacote."""
    insts = [(p[0], (p[1], p[2], p[3])) + tuple(p[4:]) for p in pieces]
    return bake_cell(kit, insts, 0.0, 8.0, 0.0, height, 512, 256, seed,
                     shop=True)


def cornice_modular(kit, name, seed, back="Brick_Plain_1", y=0.0):
    insts = []
    for x in (-1, 1, 3, 5):
        insts.append((back, (x, 0, -0.02)))
        insts.append((name, (x, y, 0)))
    return bake_cell(kit, insts, 0.0, 4.0, 0.0, 1.0, 128, 32, seed,
                     margin=0.3)


def corner_piece(kit, name, x0, x1, seed):
    insts = [(name, (0, y, 0)) for y in (-3, 0, 3)]
    return bake_cell(kit, insts, x0, x1, 0.0, 3.0, 32, 128, seed, margin=0.3)


def corner_building(kit, model, x0, x1, ya, yb, seed):
    return bake_cell(kit, [(model, (0, 0, 0))], x0, x1, ya, yb, 32, 128, seed,
                     margin=0.3)


def build_styles(kit):
    S = []
    # 0 TIJOLO: recortes do Building_Small_1 (predio real do pacote)
    B = "Building_Small_1"
    fl = [b_cells(kit, B, -2.96, 0.98, [(7.15, 10.15)], 128, 128, 3)[0][0],
          b_cells(kit, B, -2.96, 0.98, [(7.15, 10.15)], 128, 128, 4)[0][0]]
    fl2 = [b_cells(kit, B, -2.96, 0.98, [(4.15, 7.15)], 128, 128, 5)[0][0],
           b_cells(kit, B, -2.96, 0.98, [(4.15, 7.15)], 128, 128, 6)[0][0]]
    ground = tile([[b_cells(kit, B, -6.0, -2.06, [(0.0, 4.4)], 256, 256, 8,
                            shop=True)[0][0],
                    b_cells(kit, B, -2.0, 1.94, [(0.0, 4.4)], 256, 256, 9,
                            shop=True, door=("Door_2", 0.0, 1.0))[0][0]]])
    S.append(dict(
        name="TIJOLO", floor=tile([fl, fl2]), ground=ground,
        attic=tile([[b_cells(kit, B, -2.96, 0.98, [(13.25, 16.25)], 128, 128,
                             s)[0][0] for s in (10, 11)]]),
        cornice=b_cells(kit, B, -2.96, 0.98, [(15.9, 16.95)], 128, 32, 12)[0][0],
        corner=corner_building(kit, B, -7.10, -6.10, 4.15, 7.15, 13),
        ground_h=4.0, cornice_h=0.9, corner_w=0.75))
    # 1 COLUNAS: Building_Large_2
    B = "Building_Large_2"
    ground = tile([[b_cells(kit, B, -7.2, -3.2, [(0.0, 5.75)], 256, 256, 20,
                            shop=True)[0][0],
                    b_cells(kit, B, -2.0, 2.0, [(0.0, 5.75)], 256, 256, 21,
                            shop=True, door=("Door_3", 0.0, 0.0))[0][0]]])
    S.append(dict(
        name="COLUNAS",
        floor=tile(b_cells(kit, B, -1.0, 3.0, [(9.0, 12.0), (6.0, 9.0)], 128,
                           128, 22, cols=2)),
        ground=ground,
        attic=tile(b_cells(kit, B, -1.0, 3.0, [(24.2, 27.2)], 128, 128, 23,
                           cols=2)),
        cornice=b_cells(kit, B, -1.0, 3.0, [(26.95, 28.0)], 128, 32, 24)[0][0],
        corner=corner_building(kit, B, -9.0, -8.45, 9.0, 12.0, 25),
        ground_h=4.5, cornice_h=0.9, corner_w=0.5))
    # 2 PEDRA: Building_Medium_2
    B = "Building_Medium_2_001"
    door = ("Door_2", 0.0, 0.0)
    ground = tile([[b_cells(kit, B, -4.0, 0.0, [(0.0, 5.8)], 256, 256, 30,
                            shop=True, door=door)[0][0],
                    b_cells(kit, B, 0.0, 4.0, [(0.0, 5.8)], 256, 256, 31,
                            shop=True, door=door)[0][0]]])
    S.append(dict(
        name="PEDRA",
        floor=tile(b_cells(kit, B, -2.0, 2.0, [(9.1, 12.1), (6.1, 9.1)], 128,
                           128, 32, cols=2)),
        ground=ground,
        attic=tile(b_cells(kit, B, -2.0, 2.0, [(15.15, 18.15)], 128, 128, 33,
                           cols=2)),
        cornice=b_cells(kit, B, -2.0, 2.0, [(23.75, 24.99)], 128, 32, 34)[0][0],
        corner=corner_building(kit, B, -7.13, -6.25, 9.1, 12.1, 35),
        ground_h=4.8, cornice_h=1.1, corner_w=0.8))
    # 3 CALCARIO: pecas Trim_*
    floor = [("Trim_Window", 1, 0, 0), ("Trim_Window", 3, 0, 0),
             ("Trim_Column_Center", 0, 0, -0.18)]
    ground = [("Trim_FirstFloor_Window_001", x, 0, 0) for x in (1, 3, 7)]
    ground += [("DoorFrame_Trim", 5, 0, 0), ("Door_2", 5.5, 0, -0.1, WOOD)]
    ground += [("Trim_Plain_3", x, 2.9, -0.02) for x in (1, 3, 5, 7)]
    ground += [("Cornice_Trim_Center", x, 3.3, 0) for x in (1, 3, 5, 7)]
    ground += [("Trim_Column_Center", x, 0, -0.14) for x in (0, 4, 8)]
    S.append(dict(
        name="CALCARIO", floor=tile(m_cells(kit, floor, 40, 2, 2)),
        ground=ground_modular(kit, ground, 41),
        attic=tile(m_cells(kit, [("Trim_Window", 1, 0, 0),
                                 ("Trim_Window", 3, 0, 0),
                                 ("Cornice_Trim_Center", 1, -0.75, 0),
                                 ("Cornice_Trim_Center", 3, -0.75, 0)], 42,
                           1, 2)),
        cornice=cornice_modular(kit, "Cornice_Trim_Center", 43,
                                back="Trim_Plain_3"),
        corner=corner_piece(kit, "Trim_Column_Center", -0.34, 0.34, 44),
        ground_h=4.4, cornice_h=1.0, corner_w=0.6))
    # 4 ARCOS: janela curva dupla em tijolo
    floor = [("Brick_Window_CurvedDouble", 2, 0, 0),
             ("Brick_Column_Small", 0, 0, 0.0),
             ("Brick_Column_Small", 4, 0, 0.0)]
    ground = [("Metal_FirstFloor_Window", x, 0, 0) for x in (1, 3, 7)]
    ground += [("DoorFrame_Wooden", 5, 0, 0.02), ("Door_3", 5.5, 0, -0.1, WOOD)]
    ground += [("Brick_Plain_1", x, 3.0, 0) for x in (1, 3, 5, 7)]
    ground += [("Brick_Plain_1", x, 3.9, 0) for x in (1, 3, 5, 7)]
    ground += [("Cornice_Brick_Center", x, 3.5, 0) for x in (1, 3, 5, 7)]
    S.append(dict(
        name="ARCOS", floor=tile(m_cells(kit, floor, 50, 2, 2)),
        ground=ground_modular(kit, ground, 51),
        attic=tile(m_cells(kit, [("Brick_Window_Square_Single", 1, 0, 0),
                                 ("Brick_Window_Square_Single", 3, 0, 0)], 52,
                           1, 2)),
        cornice=cornice_modular(kit, "Brick_TopTrim", 53, y=-2.0),
        corner=corner_piece(kit, "Brick_Column_RedBricks", -0.14, 0.38, 54),
        ground_h=4.2, cornice_h=0.9, corner_w=0.5))
    # 5 METAL: torre de vidro e aco
    floor = [("Metal_FullWindow", 1, 0, 0), ("Metal_FullWindow", 3, 0, 0),
             ("Metal_Column_Small_Center", 0, 0, 0.0),
             ("Metal_Column_Small_Center", 4, 0, 0.0)]
    ground = [("Metal_FirstFloor_Window", x, 0, 0) for x in (1, 3, 7)]
    ground += [("DoorFrame_Metal_Single", 5, 0, 0), ("Door_2", 5.5, 0, -0.1)]
    ground += [("Metal_FirstFloor_Wall", x, 3.0, -0.01) for x in (1, 3, 5, 7)]
    ground += [("Cornice_Metal_Center", x, 3.5, 0.02) for x in (1, 3, 5, 7)]
    S.append(dict(
        name="METAL", floor=tile(m_cells(kit, floor, 60, 2, 2)),
        ground=ground_modular(kit, ground, 61),
        attic=tile(m_cells(kit, [("Metal_Window_Half", 1, 0, 0),
                                 ("Metal_Window_Half", 3, 0, 0)], 62, 1, 2)),
        cornice=cornice_modular(kit, "Cornice_Metal_Center", 63),
        corner=corner_piece(kit, "Metal_Column_Center", -0.25, 0.25, 64),
        ground_h=4.2, cornice_h=0.8, corner_w=0.4))
    # 6 QUINAS: janela dupla vermelha e branca
    floor = [("Brick_RedWhite_DoubleWindow", 2, 0, 0)]
    ground = [("Trim_FirstFloor_Window_001", x, 0, 0) for x in (1, 3, 7)]
    ground += [("DoorFrame_Trim", 5, 0, 0), ("Door_3", 5.5, 0, -0.1, WOOD)]
    ground += [("Trim_Plain_3", x, 2.9, -0.02) for x in (1, 3, 5, 7)]
    ground += [("Cornice_Trim_Center", x, 3.5, 0) for x in (1, 3, 5, 7)]
    S.append(dict(
        name="QUINAS", floor=tile(m_cells(kit, floor, 70, 2, 2)),
        ground=ground_modular(kit, ground, 71),
        attic=tile(m_cells(kit, [("Brick_Inset_Window_Curved", 2, 0, 0)], 72,
                           1, 2)),
        cornice=cornice_modular(kit, "Cornice_Trim_Center", 73),
        corner=corner_piece(kit, "Brick_Column_TrimBricks", -0.15, 0.50, 74),
        ground_h=4.2, cornice_h=1.0, corner_w=0.6))
    return S


DECALS = [
    # nome, modelo, vista, (w, h)
    ("STOP", "Decal_Stop", "top", 128, 64),
    ("ONLY", "Decal_Only", "top", 128, 64),
    ("SLOW", "Decal_Slow", "top", 128, 64),
    ("ARROW_S", "Decal_ArrowStraight", "top", 32, 128),
    ("ARROW_L", "Decal_ArrowTurnLeft", "top", 64, 128),
    ("ARROW_R", "Decal_ArrowTurnRight", "top", 64, 128),
    ("BIKE", "Decal_Bikelane", "top", 64, 64),
    ("MANHOLE", "Prop_ManholeCover", "top", 32, 32),
    ("DRAIN", "Prop_Drain", "top", 32, 32),
    ("PLANTER", "Sidewalk_Planter", "top", 64, 64),
    ("ACUNIT", "Prop_ACUnit", "front", 64, 32),
]


def bake_decal(kit, model, view, w, h):
    R, U, F = VIEWS[view]
    m = kit.model(model)
    u = m["P"].reshape(-1, 3) @ R
    v = m["P"].reshape(-1, 3) @ U
    u0, u1, v0, v1 = u.min(), u.max(), v.min(), v.max()
    b = render(kit, [(model, (0, 0, 0))], u0, u1, v0, v1, w, h, view=view,
               ss=4, margin=0.0)
    col = b["col"]
    if view == "front":
        s, _ = light(b)
        col = col * s[..., None]
    col = col[:h * 4, :w * 4]
    cov = b["cov"][:h * 4, :w * 4]
    cb = col.reshape(h, 4, w, 4, 3)
    mb = cov.reshape(h, 4, w, 4, 1).astype(np.float32)
    n = mb.sum((1, 3))
    rgb = (cb * mb).sum((1, 3)) / np.maximum(n, 1)
    if view == "top":
        rgb = np.clip(rgb * 1.05, 0, 1)
    opaque = n[..., 0] >= 7
    return rgb.astype(np.float32), opaque, (float(u1 - u0), float(v1 - v0))


# ------------------------------------------------------------ paleta
def kmeans(pix, k, seed=1):
    pix = pix.astype(np.float32)
    if len(pix) == 0:
        return np.zeros((k, 3), np.float32)
    rng = np.random.default_rng(seed)
    if len(pix) > 60000:
        pix = pix[rng.choice(len(pix), 60000, replace=False)]
    kk = min(k, len(np.unique((pix * 255).astype(np.uint8), axis=0)))
    cv2.setRNGSeed(seed)
    _, _, cen = cv2.kmeans(pix, kk, None,
                           (cv2.TERM_CRITERIA_MAX_ITER, 25, 1e-4), 2,
                           cv2.KMEANS_PP_CENTERS)
    if kk < k:
        cen = np.concatenate([cen, np.repeat(cen[-1:], k - kk, 0)])
    return cen


def nearest(pix, pal):
    out = np.zeros(len(pix), np.int64)
    for i in range(0, len(pix), 8192):
        d = ((pix[i:i + 8192, None, :] - pal[None]) ** 2).sum(-1)
        out[i:i + 8192] = d.argmin(1)
    return out


def half(rgb, mask):
    h, w = mask.shape
    nh, nw = max(1, h // 2), max(1, w // 2)
    return downsample(rgb[:nh * 2, :nw * 2], mask[:nh * 2, :nw * 2], nh, nw)


def half_decal(rgb, op):
    h, w = op.shape
    nh, nw = max(1, h // 2), max(1, w // 2)
    cb = rgb.reshape(nh, 2, nw, 2, 3)
    mb = op.reshape(nh, 2, nw, 2, 1).astype(np.float32)
    n = mb.sum((1, 3))
    out = (cb * mb).sum((1, 3)) / np.maximum(n, 1)
    return out.astype(np.float32), n[..., 0] >= 2


BAYER = (np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9],
                   [15, 7, 13, 5]], np.float32) + 0.5) / 16.0 - 0.5
LIT_TONES = [(1.00, 0.84, 0.52), (1.00, 0.94, 0.76), (0.95, 0.68, 0.36)]
PARTS = ["floor", "ground", "attic", "cornice", "corner"]


def u32(c):
    r, g, b = (np.clip(np.asarray(c) * 255 + 0.5, 0, 255)).astype(int)
    return (int(r) << 16) | (int(g) << 8) | int(b)


def log2i(v):
    n = v.bit_length() - 1
    assert (1 << n) == v, "tamanho de textura precisa ser potencia de 2: %d" % v
    return n


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    kit = Kit(sys.argv[1])
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(
        here, "..", "src", "facades_data.h")
    styles = build_styles(kit)
    blob = bytearray()
    infos, palettes, avgs, previews = [], [], [], []
    for st in styles:
        walls = [st[p][0][~st[p][1]] for p in PARTS]
        glass = [st[p][0][st[p][1]] for p in PARTS]
        wpal = kmeans(np.concatenate(walls), 192, 5)
        gpix = np.concatenate(glass)
        gpal = kmeans(gpix, 16, 6)
        pal = np.zeros((256, 3), np.float32)
        pal[:192] = wpal
        pal[192:208] = gpal
        lum = gpal @ np.array([0.30, 0.59, 0.11])
        lum = (lum - lum.min()) / max(float(lum.max() - lum.min()), 1e-6)
        for t, tone in enumerate(LIT_TONES):
            pal[208 + t * 16:224 + t * 16] = np.clip(
                np.array(tone) * (0.56 + 0.50 * lum[:, None]), 0, 1)
        palettes.append([u32(c) for c in pal])
        fl_rgb = st["floor"][0]
        avgs.append(u32(fl_rgb.reshape(-1, 3).mean(0)))
        for p in PARTS:
            rgb, gm = st[p]
            h, w = gm.shape
            off = len(blob)
            nm = 0
            prev = None
            for lvl in range(4):
                if lvl:
                    if rgb.shape[0] < 2 or rgb.shape[1] < 2:
                        break
                    rgb, gm = half(rgb, gm)
                flat = rgb.reshape(-1, 3)
                m = gm.reshape(-1)
                idx = np.zeros(len(flat), np.uint8)
                if (~m).any():
                    idx[~m] = nearest(flat[~m], wpal).astype(np.uint8)
                if m.any():
                    hh, ww = gm.shape
                    by = BAYER[np.arange(hh) % 4][:, np.arange(ww) % 4]
                    dit = flat + (by.reshape(-1) * 0.045)[:, None]
                    idx[m] = (192 + nearest(dit[m], gpal)).astype(np.uint8)
                if lvl == 0:
                    prev = pal[idx].reshape(rgb.shape)
                blob.extend(idx.tobytes())
                nm += 1
            infos.append((log2i(w), log2i(h), nm, off))
            previews.append((st["name"] + " " + p, prev))
    # decalques: paleta propria, indice 255 = transparente
    dec = [bake_decal(kit, m, v, w, h) for _, m, v, w, h in DECALS]
    dpix = np.concatenate([d[0][d[1]] for d in dec])
    dpal = np.zeros((256, 3), np.float32)
    dpal[:255] = kmeans(dpix, 255, 9)
    palettes.append([u32(c) for c in dpal])
    sizes = []
    for (name, _, _, w, h), (rgb, op, size) in zip(DECALS, dec):
        off = len(blob)
        sizes.append(size)
        nm = 0
        for lvl in range(4):
            if lvl:
                if rgb.shape[0] < 2 or rgb.shape[1] < 2:
                    break
                rgb, op = half_decal(rgb, op)
            flat = rgb.reshape(-1, 3)
            m = op.reshape(-1)
            idx = np.full(len(flat), 255, np.uint8)
            if m.any():
                idx[m] = nearest(flat[m], dpal[:255]).astype(np.uint8)
            if lvl == 0:
                p = np.where((idx == 255)[:, None], np.array([1.0, 0, 1.0]),
                             dpal[idx]).reshape(rgb.shape)
                previews.append(("decal " + name, p))
            blob.extend(idx.tobytes())
            nm += 1
        infos.append((log2i(w), log2i(h), nm, off))
    z = zlib.compress(bytes(blob), 9)

    L = []
    L.append("// GERADO por tools/bake_facades.py a partir do Downtown City")
    L.append("// MegaKit (Quaternius, CC0 1.0). Nao editar a mao.")
    L.append("#pragma once")
    L.append("#include <stdint.h>")
    L.append("enum { " + ", ".join("FAC_%s" % s["name"] for s in styles) +
             ", FAC_STYLE_N };")
    L.append("enum { FACP_FLOOR, FACP_GROUND, FACP_ATTIC, FACP_CORNICE, "
             "FACP_CORNER, FACP_N };")
    L.append("enum { " + ", ".join("DEC_%s" % d[0] for d in DECALS) +
             ", DEC_N };")
    L.append("static const int FAC_DECAL_PAL = FAC_STYLE_N;")
    L.append("static const int FAC_TEX_N = FAC_STYLE_N * FACP_N + DEC_N;")
    L.append("struct FacTexInfo { uint8_t wlog2, hlog2, nmips, pal; "
             "uint32_t offset; };")
    L.append("static const FacTexInfo FAC_TEX[FAC_TEX_N] = {")
    for i, (wl, hl, nm, off) in enumerate(infos):
        pal = i // len(PARTS) if i < len(styles) * len(PARTS) else len(styles)
        L.append("    {%d, %d, %d, %d, %du}," % (wl, hl, nm, pal, off))
    L.append("};")
    L.append("struct FacStyleInfo { float ground_h, cornice_h, corner_w; };")
    L.append("static const FacStyleInfo FAC_STYLE[FAC_STYLE_N] = {")
    for s in styles:
        L.append("    {%.2ff, %.2ff, %.2ff}, // %s" % (
            s["ground_h"], s["cornice_h"], s["corner_w"], s["name"]))
    L.append("};")
    L.append("// largura x comprimento (m) de cada decalque")
    L.append("static const float DEC_SIZE[DEC_N][2] = {")
    for (w_, h_) in sizes:
        L.append("    {%.3ff, %.3ff}," % (w_, h_))
    L.append("};")
    L.append("static const uint32_t FAC_AVG[FAC_STYLE_N] = {" +
             ", ".join("0x%06X" % a for a in avgs) + "};")
    L.append("static const uint32_t FAC_PALETTE[FAC_STYLE_N + 1][256] = {")
    for pal in palettes:
        L.append("    {")
        for i in range(0, 256, 8):
            L.append("        " + ",".join("0x%06X" % c for c in pal[i:i + 8]) +
                     ",")
        L.append("    },")
    L.append("};")
    L.append("static const uint32_t FAC_RAW_SIZE = %du;" % len(blob))
    L.append("static const uint32_t FAC_ZSIZE = %du;" % len(z))
    L.append("static const uint8_t FAC_ZDATA[%d] = {" % len(z))
    for i in range(0, len(z), 24):
        L.append(",".join("%d" % c for c in z[i:i + 24]) + ",")
    L.append("};")
    with open(out, "w") as f:
        f.write("\n".join(L) + "\n")
    print("estilos=%d texturas=%d bruto=%d KB zlib=%d KB -> %s" % (
        len(styles), len(infos), len(blob) // 1024, len(z) // 1024, out))

    prev_dir = os.environ.get("BAKE_PREVIEW")
    if prev_dir:
        os.makedirs(prev_dir, exist_ok=True)
        for name, img in previews:
            Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(
                os.path.join(prev_dir, name.replace(" ", "_") + ".png"))


if __name__ == "__main__":
    main()
