#!/usr/bin/env python3
"""Bake the calibrated Great Hall into hall.bin for the renderer.

  python3 tools/bake_hall.py "/Volumes/T7Blue/Odd Fellows/Odd-Fellows-Club/models"

Reads main_lodge_hall/shell.glb and the stained glass art; writes src/39/hall.bin.
Stage axes: x right as the audience sees it, y up, z towards the audience, metres.
"""
import json, math, struct, subprocess, sys
from pathlib import Path

MODELS = Path(sys.argv[1])
OUT = Path(__file__).resolve().parent.parent / "src/39/hall.bin"
MAX_EDGE = .55  # the raster drops triangles that cross the camera plane, so keep them small
MATS = ("MATTE GLAZE EYE BRIGHT CLOTH METAL WOOD THREAD SILK LAMP FOG PILE FIBRE MIRROR SPANGLE QUILT NYLON CAST STAIN "
        "BLACKWOOD VARNISH WET GROG PLANK PLASTER DRAPE CARPET TILE WINDOW").split()
NOCAST = 64
CLEAR = ("stage_chair", "stage_cushion", "stage_lectern", "perim_easel")  # struck for the performance


def look(n):
    """Material, colour, casts a shadow. Follows shellmat() in velvet_lodge/room_hall.py."""
    if n.startswith("floor_main"): return "PLANK", 0xb98a54, False
    if n.startswith("stage_curtain"): return "DRAPE", 0x9c1230, False
    if n.startswith("stage_dais"): return "CARPET", 0x86182a, False
    if "step_up_top" in n: return "TILE", 0xe6dccb, False
    if "gold_trim" in n: return "METAL", 0xc99a45, False
    if n.startswith(("wall_", "chamfer_", "cornice_", "balc_alcove")): return "PLASTER", 0xe9e2d2, False
    if n.startswith("ceiling"): return "PLASTER", 0xdcd7cf, False
    if n.startswith("fixture_pendant_bowl") or n.startswith("balc_lamp"): return "WINDOW", 0xffdca6, False
    if n.startswith("exit_sign"): return "WINDOW", 0x3ec98a, False
    if n.startswith("fixture") or "radiator" in n: return "METAL", 0x9d7c4b, False
    if "keys" in n: return "GLAZE", 0xf0eadc, False
    if "velvet" in n: return "SILK", 0x8a1628, False
    if "cushion" in n: return "CLOTH", 0x2f3f39, False
    if "banner" in n and "frame" not in n: return "SILK", 0x8a1628, False
    return "WOOD", 0x55301d, False


verts, faces, seen = [], [], {}
rgb = lambda c: ((c >> 16) & 255, (c >> 8) & 255, c & 255)


def vertex(p, col, n):
    k = (tuple(round(x, 5) for x in p), col, tuple(round(x, 2) for x in n))
    if k not in seen:
        seen[k] = len(verts)
        verts.append((*p, *col, *p, *n))
    return seen[k]


def triangle(t, col, mat):
    stack = [t]
    while stack:
        t = stack.pop()
        e = [math.dist(t[i][0], t[(i + 1) % 3][0]) for i in range(3)]
        i = e.index(max(e))
        if e[i] <= MAX_EDGE:
            faces.append((*(vertex(p, col, n) for p, n in t), mat))
            continue
        a, b, c = t[i], t[(i + 1) % 3], t[(i + 2) % 3]
        if a > b:  # same midpoint from both sides
            m = tuple(tuple((x + y) / 2 for x, y in zip(*q)) for q in zip(b, a))
        else:
            m = tuple(tuple((x + y) / 2 for x, y in zip(*q)) for q in zip(a, b))
        stack += [(a, m, c), (m, b, c)]


raw = (MODELS / "main_lodge_hall/shell.glb").read_bytes()
n = struct.unpack("<I", raw[12:16])[0]
gltf, blob = json.loads(raw[20:20 + n]), raw[28 + n:]


def accessor(i):
    a = gltf["accessors"][i]
    v = gltf["bufferViews"][a["bufferView"]]
    fmt = {5126: "f", 5125: "I", 5123: "H", 5121: "B"}[a["componentType"]]
    k = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
    size = struct.calcsize(fmt) * k
    step, start = v.get("byteStride", size), v.get("byteOffset", 0) + a.get("byteOffset", 0)
    return [struct.unpack_from(f"<{k}{fmt}", blob, start + j * step) for j in range(a["count"])]


def matrix(nd):
    if "matrix" in nd:
        m = nd["matrix"]
        return [[m[c * 4 + r] for c in range(4)] for r in range(3)]
    x, y, z, w = nd.get("rotation", (0, 0, 0, 1))
    s, t = nd.get("scale", (1, 1, 1)), nd.get("translation", (0, 0, 0))
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return [[r[i][j] * s[j] for j in range(3)] + [t[i]] for i in range(3)]


def times(a, b):
    b = b + [[0, 0, 0, 1]]
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(3)]


def walk(i, parent):
    m = times(parent, matrix(gltf["nodes"][i]))
    yield gltf["nodes"][i], m
    for c in gltf["nodes"][i].get("children", ()):
        yield from walk(c, m)


same = [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0]]
for nd, m in [x for r in gltf["scenes"][gltf.get("scene", 0)]["nodes"] for x in walk(r, same)]:
    name = nd.get("name", "")
    if "mesh" not in nd or name.startswith(CLEAR):
        continue
    mat, col, cast = look(name)
    code = MATS.index(mat) | (0 if cast else NOCAST)
    for prim in gltf["meshes"][nd["mesh"]]["primitives"]:
        P = [tuple(sum(m[r][c] * p[c] for c in range(3)) + m[r][3] for r in range(3)) for p in accessor(prim["attributes"]["POSITION"])]
        P = [(-z, y, x) for x, y, z in P]
        I = [i[0] for i in accessor(prim["indices"])]
        if "NORMAL" in prim["attributes"]:
            N = [tuple(sum(m[r][c] * p[c] for c in range(3)) for r in range(3)) for p in accessor(prim["attributes"]["NORMAL"])]
            N = [(-z, y, x) for x, y, z in N]
        for j in range(0, len(I), 3):
            t = [P[i] for i in I[j:j + 3]]
            u, v = ([t[k][i] - t[0][i] for i in range(3)] for k in (1, 2))
            f = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            l = math.hypot(*f)
            if l < 1e-10:
                continue
            f = tuple(x / l for x in f)
            c = rgb(col)
            if mat == "TILE":  # 0.305 m checker, coloured in the shader
                f = (0., 1., 0.) if abs(f[1]) > .9 else f
            triangle([(p, N[i] if "NORMAL" in prim["attributes"] else f) for p, i in zip(t, I[j:j + 3])], c, code)
print("hall", len(verts), "vertices", len(faces), "triangles")


def image(path, w, h):
    d = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path), "-vf", f"scale={w}:{h}:flags=area", "-frames:v", "1",
                                 "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
    assert len(d) == w * h * 3
    return lambda x, y: tuple(d[(min(h - 1, max(0, y)) * w + min(w - 1, max(0, x))) * 3:][:3])


# The four stained glass windows, as finely divided coloured panes. Openings from velvet_lodge/room_hall.py.
GLASS, HW = MATS.index("WINDOW") | NOCAST, .99
for i, along in enumerate((-4.92, -1.76, 1.76, 4.92), 1):
    for kind, y0, y1, nx, ny in (("panel", 1.10, 4.02, 150, 220), ("lunette", 4.16, 4.16 + HW, 150, 75)):
        px = image(MODELS / f"velvet_lodge/textures/glass_{kind}_{i}.jpg", nx, ny)
        for r in range(ny):
            for c in range(nx):
                u = [2 * (c + d) / nx - 1 for d in (0, 1)]
                y = [y1 + (y0 - y1) * (r + d) / ny for d in (0, 1)]
                if kind == "lunette" and math.hypot(u[0] / 2 + u[1] / 2, (y[0] / 2 + y[1] / 2 - y0) / HW) > 1:
                    continue
                col, b = px(c, r), len(verts)
                for yy, uu in ((y[0], u[0]), (y[0], u[1]), (y[1], u[1]), (y[1], u[0])):
                    q = (6.50, yy, along + uu * HW)
                    verts.append((*q, *col, *q, -1., 0., 0.))
                faces += [(b, b + 1, b + 2, GLASS), (b, b + 2, b + 3, GLASS)]
# Dusk behind the two plain windows beside the curtain, with their sash bars.
for x in (-3.82, 3.82):
    for r in range(24):
        for c in range(10):
            y = [1.10 + 4.05 * (r + d) / 24 for d in (0, 1)]
            u = [x + .74 * (2 * (c + d) / 10 - 1) for d in (0, 1)]
            k = .55 + .45 * r / 24
            t = [((a, b, -7.66), (0., 0., 1.)) for a, b in ((u[0], y[0]), (u[1], y[0]), (u[1], y[1]), (u[0], y[1]))]
            for tri in ((0, 1, 2), (0, 2, 3)):
                triangle([t[j] for j in tri], (38 * k, 52 * k, 104 * k), GLASS)
    for y in (1.95, 2.78, 3.60, 4.37):
        t = [((x + a * .72, y + b * .03, -7.60), (0., 0., 1.)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for tri in ((0, 1, 2), (0, 2, 3)):
            triangle([t[j] for j in tri], rgb(0x55301d), MATS.index("WOOD") | NOCAST)
with open(OUT, "wb") as f:
    f.write(struct.pack("<2i", len(verts), len(faces)))
    f.write(b"".join(struct.pack("<12f", *v) for v in verts))
    f.write(b"".join(struct.pack("<4i", *q) for q in faces))
print("total", len(verts), "vertices", len(faces), "triangles", OUT.stat().st_size >> 10, "KB")
