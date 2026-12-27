#!/usr/bin/env python3
"""Time the C++ renderer on every core against the Metal port, without encoding.

  python3 tests/bench_metal.py [PROJECT] [WIDTH ...]
"""
import statistics, sys, time
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
from pathlib import Path

sys.dont_write_bytecode = True
loader = SourceFileLoader("film", str(Path(__file__).resolve().parent.parent / "film"))
film = module_from_spec(spec_from_loader("film", loader))
loader.exec_module(film)

name = sys.argv[1] if len(sys.argv) > 1 else "string-ballet"
cpu, metal = film.Project(name), film.Project(name, True)
cpu.build(), metal.build()
for w in map(int, sys.argv[2:] or (1024, 1920)):
    h, took = w * 9 // 16, {"C++": [], "Metal": []}
    for _ in range(3):  # alternate, so background load hits both
        for label, p, jobs, chunk in (("C++", cpu, film.os.cpu_count(), 3), ("Metal", metal, 1, 144)):
            t = time.perf_counter()
            assert sum(len(f) for f in film.frames(p, w, h, 0, 144, jobs, chunk)) == 144 * w * h * 3
            took[label].append(time.perf_counter() - t)
    c, m = (statistics.median(took[k]) for k in took)
    print(f"{w}x{h}  C++ {c:.2f}s  Metal {m:.2f}s  {c / m:.1f}x   runs: "
          + "  ".join(f"{k} {', '.join(f'{x:.2f}' for x in v)}" for k, v in took.items()), flush=True)
