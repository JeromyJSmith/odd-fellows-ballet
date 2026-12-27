# Great Hall ballet

A 30-second film: three marionettes wake on the stage of the Great Hall at the Boulder Odd Fellows Lodge, their strings let go, and they dance free.

```bash
bash make.sh          # 1080p film with music, out/great-hall-ballet.mp4
bash make.sh 3840     # 4K
```

- `live/`: the live show, directed by typing. Start it with `live/start.command`. See `live/HANDOFF.md`.
- `src/39/cast.hpp`: the puppets and the room, shared by the film and the live show.
- `src/39/d.hpp`: choreography (`score`), strings, cameras, light cues and set dressing (`shoot`).
- `src/39/pigment.hpp`: finishes for the oak floor, plaster, curtain, carpet and tile.
- `tools/bake_hall.py`: turns the calibrated hall model into `src/39/hall.bin`. Git ignores that 50 MB file. Rebuild it with:

```bash
python3 tools/bake_hall.py "/Volumes/T7Blue/Odd Fellows/Odd-Fellows-Club/models"
```

- `tools/score.py`: the original waltz, 90 bpm. One beat is 16 frames, one bar is 48.

The stage chairs, lectern and easel in the model are left out for the performance. The footlights, wall colours and rose petals are additions.

Based on style 39d from cpp-3d-styles.

Check Metal against C++ at full size: `./film verify great-hall-ballet --metal --width 1024 --start 540 --frames 32`. At thumbnail widths the threads are thinner than a pixel and the check fails.
