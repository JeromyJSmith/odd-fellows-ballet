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

## Metal port of string-ballet (39d)

Measured 27 December 2026 on the same machine. 144 frames, no encoding, C++ on 16 processes against one Metal process. Medians of three runs; 4K is one run.

| Size | C++, all cores | Metal | Gain |
| --- | ---: | ---: | ---: |
| 1024 x 576 | 2.19 s | 0.48 s | 4.6x |
| 1920 x 1080 | 7.02 s | 1.04 s | 6.7x |
| 3840 x 2160 | 29.2 s | 3.5 s | 8.2x |

With encoding, `./film render string-ballet` takes 2.6 s and `--metal` 0.8 s at 1024 x 576; 8.3 s and 1.8 s at 1920 x 1080. Repeat the table with `python3 tests/bench_metal.py`.

- **Split.** Building the scene takes about 1 ms of a 163 ms C++ frame, so it stays in C++. Raster, shadows, shading, lens blur and print run on the GPU (`projects/string-ballet/src/39/metal/`).
- **Shared code.** `material.hpp` and `pigment.hpp` compile into both renderers, so poses, geometry, lights and materials need one edit. Changes to raster, `shade`, `ao`, `resolve` or `print` must be made in both.
- **Pixels.** At 1024 x 576, 98.8% match C++ exactly and 99.7% are within 2 levels of 255. The worst frame is 53.5 dB PSNR. About 0.01% differ by more than 16, mostly single pixels on edges.
- **Repeatable.** Metal output is byte-identical between runs and frame ranges on this machine. `./film verify string-ballet --metal` checks that and the distance from C++.
- **Other takes.** The port also draws 39a, 39b and 39c (lowest frame 56.8 dB), because they share this source folder. Other sources need their own port.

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
3. **Port that film's per-pixel shading to Metal.** Use string-ballet as the pattern. Keep the C++ version as the reference.
4. **Avoid denoisers, upscalers and frame interpolation for finals.** They can remove or invent grain, scratches and print texture.
