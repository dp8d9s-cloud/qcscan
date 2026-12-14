# qcscan

A tiny single-file C++17 command-line tool that scans a video file for common
rendering / editing defects and writes a Markdown report.

## What it detects

- **Duplicate / frozen runs** — consecutive near-identical frames, reported as
  frame ranges with timestamps (catches freeze frames and accidental
  duplicated segments in rendered videos).
- **Black frames / runs** — frames whose mean luma is near zero, reported the
  same way.
- **Scene cuts** — hard cuts between shots, reported as frame index,
  timestamp, and the difference value that triggered the detection
  (adjacent-frame difference above a threshold).
- **Audio analysis** — overall peak and RMS levels in dBFS, plus silent runs
  (passages below a configurable level for at least a configurable duration).
  A peak above −1 dBFS is flagged as near-clipping. Videos without an audio
  stream are reported as such, not an error.
- **Header stats** — resolution, fps, total frames, duration.

Frame indices are zero-based and both endpoints of a run are inclusive.

## Requirements

- A C++17 compiler (tested with g++).
- `ffmpeg` and `ffprobe` on PATH (used for decoding and probing only).

## Build

```sh
g++ -O3 -std=c++17 -o qcscan qcscan.cpp
```

## Usage

```sh
./qcscan <video.mp4> [--dup-threshold X] [--black-threshold Y]
                     [--cut-threshold Z] [--silence-threshold DB]
                     [--silence-duration S] [--out report.md]
```

Defaults: duplicate mean-absolute-difference ≤ 0.5 (0–255 scale),
black mean BT.601 luma ≤ 10, scene-cut adjacent-frame difference > 40,
silence = RMS below −50 dBFS for at least 0.5 s.

## Verification

The tool was verified against synthetic ground truth: a clean control video
(zero defects) and a defect video with a planted 12-frame freeze and a planted
10-frame black segment. Both planted defects were detected with zero frame
error and the clean control produced zero false positives. See
[SCORECARD.md](SCORECARD.md) for the full scoring.

v2 (scene cuts + audio) was verified the same way against a second ground
truth set — planted hard cuts at exact frames, a planted 1.0 s silence, and
known audio levels — with an independent re-compilation and re-run. All
checks passed, including the full v1 regression set. See
[SCORECARD_V2.md](SCORECARD_V2.md).

## Why

Independent creators who render music videos and short films with AI and
code-based pipelines need a fast, deterministic first-pass QC check before
human review. qcscan is that check: no ML, no dependencies beyond ffmpeg,
byte-identical reports on re-runs.

## License

MIT — see [LICENSE](LICENSE).
