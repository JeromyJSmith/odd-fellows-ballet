# Working here

- Use `./film` for search, copies, previews and renders. Upstream's `run.sh` does the same work on one core.
- Edit only `projects/<name>/src`. Never edit `cpp-3d-styles-main/`; extract a copy with `./film new STYLE NAME`.
- Run `./film show STYLE` before editing. It names the functions to change and the ones to keep. Do not read the whole library.
- Work cheap to expensive: one still, a short range (`--start 40 --frames 24 --width 512`), then the full film.
- Every frame must depend only on its frame number. Simulations must be recomputed from frame 0 or solved in closed form. Run `./film verify NAME` after changing motion or state.
- `--metal` on preview, render and verify uses a project's Metal port, if it has one (`string-ballet` does). C++ is the reference: after changing either renderer run `./film verify NAME --metal`.
- Do not spend time on compiler flags, LTO or PGO. They were measured and did nothing (`docs/speed.md`).
- For directing and review, follow `cpp-3d-styles-main/skills/code-to-video-cpp/SKILL.md`. Its final review step names an outside model and plugin; if unavailable, say the review was not done.
- New action for the live ballet: use the `add-action` skill (`.claude/skills/add-action/SKILL.md`). One action, one folder, one pull request. Only the person running the show updates it.
- This repository is public. Never commit `.env`, entry codes, guest links, voice recordings, photos of people or email addresses.
