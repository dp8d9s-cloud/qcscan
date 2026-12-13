# SCORECARD — qcscan vs GROUND_TRUTH (scored by the caller, independently re-run)

Tool: `qcscan.cpp` (166 lines, single-file C++17, stdlib + popen to ffmpeg/ffprobe only).
Defaults chosen by Astra: dup threshold = mean absolute RGB difference ≤ 0.5 (0–255); black threshold = mean BT.601 luma ≤ 10.

## Header stats
| Video | Expected | Reported | Verdict |
|---|---|---|---|
| clean.mp4 | 640x360, 24 fps, 48 frames, 2.0 s | 640x360, 24 fps, 48 frames, 2.000000 s | EXACT |
| defect.mp4 | 640x360, 24 fps, 96 frames, 4.0 s | 640x360, 24 fps, 96 frames, 4.000000 s | EXACT |

## clean.mp4 (negative control)
- Duplicate runs reported: **0** — expected 0. No false positives.
- Black runs reported: **0** — expected 0. No false positives.

## defect.mp4 (planted defects)
| Planted defect | Expected | Reported | Start err | End err | Verdict |
|---|---|---|---|---|---|
| Freeze (dup run) | frames 24–35, 1.000–1.458 s | frames 24–35, 1.000000–1.458333 s | 0 | 0 | **HIT, exact** |
| Black run | frames 46–55, 1.917–2.292 s | frames 46–55, 1.916667–2.291667 s | 0 | 0 | **HIT, exact** |

- Misses: **none.**
- False positives: **none** — nothing reported outside the planted ranges on either video.

## One nuance (disclosed by Astra itself, verified as factually true)
The duplicate/frozen category also lists frames **46–55** (the black run), so the duplicate-run count is 2 where GROUND_TRUTH's wording expected "exactly one" duplicate run. Those frames genuinely are consecutive identical frames (pure black repeated), so the detection is factually correct — it is a category overlap on a planted segment, not a false alarm. Astra documented this design choice in BUILD_NOTES.md ("a static black interval counts in both categories"). A stricter scoring that forbids the overlap would mark the duplicate count 2 vs 1; every other number is exact.

## Robustness spot checks (caller's own runs)
- Caller's independent recompile (`g++ -O3 -std=c++17 -Wall`): clean, no warnings. Caller's rerun of the tool reproduced both of Astra's report files **byte-identical**.
- `--dup-threshold 0.05` on defect.mp4: freeze 24–35 still detected (detection is not balanced on a knife-edge threshold; planted freeze MAD ≈ 0.02 vs normal motion ≈ 1.8).
- Astra's sensitivity claims reproduced exactly: `--dup-threshold 2` on clean.mp4 → 5 false runs (Astra said five); `--dup-threshold 0` on defect.mp4 → only frames 34–35 of the freeze caught (Astra said exactly that).

## Verdict
**Pass, essentially perfect.** Both planted defects found with zero frame error and zero timestamp error; clean control perfectly clean; header stats exact. Only imperfection is the disclosed black/freeze double-counting nuance.
