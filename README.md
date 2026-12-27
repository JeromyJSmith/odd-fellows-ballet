# C++ film workspace

A fast local setup on top of [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles): 630 film looks, each a small C++ program that draws its frames on the CPU.

```sh
./film doctor                       # check tools
./film find "rain soaked neon"      # search the styles
./film show 503                     # recipe and where to edit
./film new 503 ferry                # editable copy in projects/ferry
./film preview ferry 76             # one still in projects/ferry/out
./film render ferry --width 512     # quick look at the motion
./film render ferry                 # final MP4, 1024 x 576
./film verify ferry                 # after edits: parallel frames equal serial ones
```

| Path | What it is |
| --- | --- |
| `film` | The runner. Python 3 standard library only. |
| `projects/` | Your films. Start in `src/`; finished files go to `out/`. |
| `cpp-3d-styles-main/` | Upstream download. Leave it unmodified. Ignored by Git, so a fresh clone needs it downloaded again. |
| `docs/speed.md` | What was measured, what helped, what to try next. |
| `docs/research.md` | Videos, tutorials and repos worth using. |
| `tests/` | `python3 -m unittest discover -s tests` takes seconds. `sweep_independence.py` checks all 630 styles in about 7 minutes. |

Needs clang++ with C++20, FFmpeg with libx264, and Python 3.9 or later.

## The live ballet

[`projects/great-hall-ballet`](projects/great-hall-ballet) is a live puppet show for the Great Hall of the Boulder Odd Fellows Lodge. People type or tap what the dancers should do. Start with [`live/HANDOFF.md`](projects/great-hall-ballet/live/HANDOFF.md). It needs a Mac to draw the picture.

Not in this repository: keys, the announcer's voice recordings, and `hall.bin`, the 50 MB room made from the lodge model.

## Credits

The film styles this grew from are [cpp-3d-styles](https://github.com/petergpt/cpp-3d-styles) by petergpt and contributors, under the MIT licence in `LICENSE-cpp-3d-styles`.
