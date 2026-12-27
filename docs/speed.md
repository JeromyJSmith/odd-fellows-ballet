# Speed

There is no model inference here. The time goes into C++ programs drawing pixels on the CPU.

Measured 26 December 2026 on an M3 Max (16 cores), Apple clang 21, 144 frames at 1024 x 576.

## What worked: draw frames in parallel

Upstream runs one renderer on one core. Each renderer already accepts a frame range, so `film` runs 16 at once in ranges of 3 frames and feeds one encoder in order.

| Style | One renderer, no encode | `./film render`, with encode |
| --- | ---: | ---: |
| 39d (#188) Gravity string ballet | 23 s | 2.4 s |
| 48b (#426) | 31 s | 3.7 s |
| 126c (#503) Wet streets at night | 46 s | 8 s |

Build time is extra: 1 to 6 s, and only when a source file changes.

The raw frames were byte-identical for all three. For all 630 styles, sampled small frames drawn alone matched the same frames drawn in sequence (`tests/sweep_independence.py`).

## What did nothing

Single-renderer times against upstream's own flags:

| Build | #503 | 39d | #426 |
| --- | ---: | ---: | ---: |
| Upstream flags | 45.3 s | 22.6 s | 31.2 s |
| `-mcpu=native` | 45.0 s | 22.6 s | 31.4 s |
| plus LTO | 45.0 s | 23.5 s | 32.0 s |
| plus PGO | 44.9 s | 23.0 s | not run |

Most of these also changed the pixels, so `film` keeps each style's own flags. Encoding takes about 0.9 s alone, so a faster encoder gains little; `--draft` uses the hardware one.

## Known limits

- #503 gains only about 6x. Building its street takes roughly 0.7 s per process, and it scales worse than the others even with few restarts. Memory bandwidth is a possible cause; it has not been profiled.
- Apple clang 21 crashes on source 12 (styles 12a to 12d) at `-O3`. `./film new` adds `-fno-vectorize` for those.

## Next, in order

1. **Preview smaller.** Half width is a quarter of the pixels.
2. **Profile the one slow film you care about.** Skip work with bounds, and cache scene setup that never changes.
3. **Port that film's per-pixel shading to Metal.** The best route for another large step. Estimate 5 to 15x over all CPU cores for simple per-pixel styles, less for others; nobody has measured this repo. Share one header between C++ and Metal, and keep the C++ version as the reference. Metal has no `double`, and pixels will not match exactly.
4. **Avoid denoisers, upscalers and frame interpolation for finals.** They can remove or invent grain, scratches and print texture.
