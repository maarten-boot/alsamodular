# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, after PR #3 merge. Overwrite on each crosscheck.

## Current state
- Repo github.com/maarten-boot/alsamodular. User pushes and merges; Claude commits locally, reads GitHub with `gh` only.
- master e8ed0a9 contains everything; CI (`.github/workflows/build.yml`) green on master (run 50302274372).
  - PR #1 analysis/static-check: F1–F28, B1–B3, B5, M1/M2/M5–M7 (Findings.md).
  - PR #2 feature/autoconnect: Spec S12–S16 — JACK outs → speakers, hardware MIDI auto-subscribe + hot-plug, re-exec under pw-jack when no JACK server, ALSA read/write desktop backend (playback only), starter patch, prefs + `--no-autoconnect`. Software MIDI (VMPK) deliberately not auto-connected.
  - PR #3 ci/github-actions: Ubuntu 24.04 gcc + clang build, smoke test under `jackd --no-realtime -d dummy` (12 runs per compiler, rc 124 = pass), gdb backtrace on failure, actions pinned to SHAs. CI found F29 (vocoder crash: JACK cyclesize 0 at module creation) → fixed d8da272.
- This branch: docs/handover-after-ci (this Handover + Plan next steps), not pushed.
- Merged branches still exist (remote + local); deletion is up to the user.

## Where work stopped
- Agreed scope done and merged. Waiting for user manual checks.

## Next steps
1. User pushes docs/handover-after-ci and merges it (or PR).
2. User manual checks: T50 (USB keyboard, Ubuntu 24.04), T15, T18, T19, T22, T39, listen T30–T32, CPU T36 (Tests.md).
3. Optional follow-ups (Plan "Next steps"): translations, starter title, --nogui option bug, vocoder rebuild on buffer change, CI sanitizer job, Qt6, M-items.

## Open decisions (user)
- Which follow-ups, if any. Delete merged branches?

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK. Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- This session's scratch builds (may vanish): `/tmp/claude-1000/s/593574920676/scratchpad/{b-gcc,b-clang,inst}`, fake HW MIDI keyboard `.../scratchpad/tools/fakekbd <secs>` (plays notes on real speakers if ams is connected).
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- User cannot see Claude's /tmp: give paths under `./tmp/`, relative to repo root.
- CI step shell is `bash -e`: catch expected non-zero exit codes (`|| rc=$?`).
- Runner: no /dev/snd/seq (ams warns, runs on), no realtime (jackd --no-realtime).
- Host: PipeWire + pipewire-jack, no pipewire-alsa (`pulse` pcm used by the desktop backend). First ams instance is ams_1 (prefs ams_1.cfg).
- Tests with auto-connect play through the real speakers; use --no-autoconnect for silent runs.
- Max 2 parallel build jobs. Set HOME to a temp dir when running ams.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F29 last)
3. `.github/workflows/build.yml`
