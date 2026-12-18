# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, after b9cbf49 (branch fix/vocoder-slider). Overwrite on each crosscheck.

## Current st## Current state
- master 4434dd8 = PR #1–#7 merged (analysis F1–F30, auto-connect S12–S16, CI build.yml + sanitize.yml, vocoder FFT rebuild S17, --nogui S18, starter title S19, sanitize S20). CI green, no releases.
- Branch fix/vocoder-slider (local, not pushed): b9cbf49 vocoder Bins/Channel slider max fixed 999 (S21, T57 auto part PASS). PR text: `tmp/pr/fix-vocoder-slider.md`.
- User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- S21 done and committed; waiting for user push + PR. Its CI runs build and sanitize (paths include src/m_vocoder.*).

## Next steps
1. User pushes fix/vocoder-slider, opens PR with tmp/pr/fix-vocoder-slider.md; check `gh run list` (build + sanitize).
2. Manual: T57 GUI part, T55, older T50, T15, T18, T19, T22, T39, T30–T32, T36 (Tests.md).
3. Remaining follow-ups (Plan): .ts translations (out of scope so far), Qt6 (B4, later), M3, M4, M8–M12 (not now).

ions (user)
- More follow-ups or stop here. Delete branch fix/followups after merge?

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch builds (may vanish): `/tmp/claude-1000/s/609666866767/scratchpad/{b,inst}` (gcc), older `/tmp/claude-1000/s/593574920676/scratchpad/{b-gcc,b-clang,inst}`, fake HW MIDI keyboard `.../scratchpad/tools/fakekbd <secs>` (plays notes on real speakers if ams is connected).
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- User cannot see Claude's /tmp: give paths under `./tmp/`, relative to repo root.
- CI step shell is `bash -e`: catch expected non-zero exit codes (`|| rc=$?`).
- Runner: no /dev/snd/seq (ams warns, runs on), no realtime (jackd --no-realtime).
- Host: PipeWire + pipewire-jack, no pipewire-alsa (`pulse` pcm used by the desktop backend). First ams instance is ams_1 (prefs ams_1.cfg).
- Vocoder buffer test locally: `pw-metadata -n settings 0 clock.force-quantum N` changes desktop audio globally; reset with 0.
- Tests with auto-connect play through the real speakers; use --no-autoconnect for silent runs.
- Max 2 parallel build jobs. Set HOME to a temp dir when running ams.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F29 last)
3. `.github/workflows/build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
