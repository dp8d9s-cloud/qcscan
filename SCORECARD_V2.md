# qcscan v2 — Independent Scorecard

Scored by independent re-compilation and re-run (not the builder's own binary)
on 2026-12-14. Ground truth: GROUND_TRUTH.md (v1) and GROUND_TRUTH_V2.md (v2).

## v1 regression (must stay perfect)

| Check | Expected | v2 result | Verdict |
|---|---|---|---|
| clean.mp4 duplicate runs | 0 | 0 | PASS |
| clean.mp4 black runs | 0 | 0 | PASS |
| defect.mp4 freeze run | frames 24–35 | frames 24–35 | PASS |
| defect.mp4 black run | frames 46–55 | frames 46–55 | PASS |

Note: v1's binary additionally listed the black run as a duplicate run.
v2 excludes duplicate ranges fully contained in black runs, so its report
now matches GROUND_TRUTH.md exactly. Detection algorithm unchanged; this is
a disclosed reporting change, not a regression.

## v2 additions

| Check | Expected | v2 result | Verdict |
|---|---|---|---|
| defect2.mp4 scene cuts | frames 30 / 60 / 90 | frames 30 / 60 / 90 (1.250 / 2.500 / 3.750 s) | PASS |
| clean2.mp4 scene cuts | 0 | 0 | PASS |
| defect2.mp4 silent run | 2.000–3.000 s | 2.000–3.000 s | PASS |
| clean2.mp4 silent runs | 0 | 0 | PASS |
| defect2.mp4 overall peak | ≈ −1.00 dBFS (±1.5 dB) | −1.0016 dBFS | PASS |
| clean2.mp4 overall peak | ≈ −20.00 dBFS | −20.002 dBFS | PASS |
| v1 files have no audio stream | handled gracefully | "No audio stream." reported | PASS |

Known material artifacts (excluded from scoring, documented in
GROUND_TRUTH_V2.md): the v1 duplicate detector fires inside defect2's solid
color segments and across clean2's slow gradient, because their adjacent-frame
MAD falls under the v1 duplicate threshold. This is correct v1 behavior on
synthetic material, not a v2 defect.

## Build facts

- One Codex session (GPT-6.3 Astra), 16,019 tokens, ~3 min, no retries.
- Source grew 166 → 259 lines; compiles clean with -Wall.
- Cut detection: adjacent-frame RGB MAD, default threshold 40.
- Audio: ffmpeg-decoded samples; silence = 20 ms RMS windows below
  −50 dBFS for ≥ 0.5 s.
