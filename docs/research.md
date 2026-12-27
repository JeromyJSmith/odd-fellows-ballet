# Research

Collected 26 December 2026. Speed figures are the sources' own.

## Your two links

- [The video](https://www.youtube.com/watch?v=yOc9HQJdjRQ) is a beginner walkthrough by Alex Hitt, not the repo's author. It adapts #503. It says rendering uses all CPU cores; the shipped script uses one.
- [Style 39d](https://cpp-3d-styles.petergostev.chatgpt.site/#39d) is #188, Gravity string ballet: a marionette caught by one taut thread. A copy is in `projects/string-ballet`.

## Watch first

- [Claude Code making a film this way on an M1](https://www.youtube.com/watch?v=BQK_2ssOFhM): 288 frames at 1080p split over 8 cores in just under 5 minutes.
- [C++ against Three.js](https://www.youtube.com/watch?v=ECFNtec2wPc): C++ won a ferry shot, Three.js won a flat, text-heavy one.

## Learn technique

- [Distance functions](https://iquilezles.org/articles/distfunctions/) and [bounding them for speed](https://iquilezles.org/articles/sdfbounding/), Inigo Quilez
- [Raymarching workshop](https://github.com/electricsquare/raymarching-workshop) (MIT)
- [Ray Tracing in One Weekend series](https://raytracing.github.io/) (CC0)
- [Spring roll call](https://theorangeduck.com/page/spring-roll-call): closed-form springs, which suit frame-independent motion

## Borrow code

- [polyglot-films](https://github.com/petergpt/polyglot-films) (MIT): same author, six scenes in 25 toolsets. Mean render: Metal 16.3 s, C++ 80.4 s, though C++ was rated higher for quality.
- [cpp-motion-guide](https://github.com/cth9191/cpp-motion-guide) (MIT): C++ previews using Metal with a CPU fallback
- [Upstream PR 4](https://github.com/petergpt/cpp-3d-styles/pull/4): a similar parallel printer, unmerged. Reports #503 going from 476 s to 147 s on 4 cores.
- [Google Highway](https://github.com/google/highway) (Apache-2.0 or BSD-3) and [ISPC](https://github.com/ispc/ispc): vector code for hot loops

## Metal

- [metal-cpp](https://github.com/apple/metal-cpp) (Apache-2.0)
- [Sharing headers between C++ and Metal](https://developer.apple.com/documentation/metal/writing-reusable-gpu-functions-with-generic-pointers.md)
- [Path-Tracer](https://github.com/jinhgkim/Path-Tracer) (MIT): metal-cpp example with CPU and GPU timings
