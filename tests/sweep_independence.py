#!/usr/bin/env python3
"""Check, for every style, that frames drawn alone match frames drawn in sequence.

Builds each style in a scratch folder and compares small frames. Takes a few minutes.
Usage: python3 tests/sweep_independence.py SCRATCH_DIR [ID ...]
"""
import collections, json, os, shutil, subprocess as sp, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "cpp-3d-styles-main/skills/code-to-video-cpp/library"
W, H = 128, 72
LAST, PROBES = 144, ((1, 1), (47, 2), (100, 3), (143, 1))
scratch = Path(sys.argv[1]).resolve()
want = set(sys.argv[2:])
groups = collections.defaultdict(list)
for f in (LIB / "recipes").glob("[0-9]*.json"):
    i = json.loads(f.read_text())["id"]
    if not want or i in want:
        own = LIB / "source" / i / "src" / i[:-1]
        groups[own if own.is_dir() else LIB / "source" / i[:-1]].append(i)


def draw(cwd, letter, first, count):
    b = sp.run(["./render", letter, str(W), str(H), str(first), str(count)], cwd=cwd, stdout=sp.PIPE,
               stderr=sp.DEVNULL, timeout=600, check=True).stdout
    assert len(b) == count * W * H * 3, f"{len(b)} bytes for {count} frames"
    return b


def check(item):
    src, ids = item
    d = scratch / ids[0]
    try:
        shutil.copytree(src, d, dirs_exist_ok=True)
        (d / "scratch").mkdir(exist_ok=True)
        if src.name == "12":  # same workaround as ./film new
            script = d / "build.sh"
            script.write_text(script.read_text().replace("-O3", "-O3 -fno-vectorize"))
        sp.run(["bash", "build.sh"], cwd=d, check=True, capture_output=True)
    except Exception as e:
        return [(i, f"build failed: {e}") for i in ids]
    out = []
    for i in ids:
        try:
            whole, size = draw(d, i[-1], 0, LAST), W * H * 3
            bad = [a for a, n in PROBES if draw(d, i[-1], a, n) != whole[a * size:(a + n) * size]]
            out.append((i, f"differs at {bad}" if bad else "ok"))
        except Exception as e:
            out.append((i, f"run failed: {e}"))
    return out


scratch.mkdir(parents=True, exist_ok=True)
with ThreadPoolExecutor(max(1, os.cpu_count() - 2)) as pool:
    results = dict(r for rs in pool.map(check, groups.items()) for r in rs)
print(collections.Counter("ok" if v == "ok" else v.split(":")[0].split(" at")[0] for v in results.values()))
for k, v in sorted(results.items()):
    if v != "ok":
        print(k, v)
sys.exit(any(v != "ok" for v in results.values()))
