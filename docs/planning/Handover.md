# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, after follow-ups commit 0f68e70 (branch fix/followups). Overwrite on each crosscheck.

## Current state
- Repo github.com/maarten-boot/alsamodular. User pushes and merges; Claude commits locally, reads GitHub with `gh` only.
- master e8ed0a9 contains everything; CI (`.github/workflows/build.yml`) green on master (run 50302274372).
  - PR #1 analysis/static-check: F1–F28, B1–B3, B5, M1/M2/M5–M7 (Findings.md).
  - PR #2 feature/autoconnect: Spec S12–S16 — JACK outs → speakers, hardware MIDI auto-subscribe + hot-plug, re-exec under pw-jack when no JACK server, ALSA read/write desktop backend (playback only), starter patch, prefs + `--no-autoconnect`. Software MIDI (VMPK) deliberately not auto-connected.
  - PR #3 ci/github-actions: Ubuntu 24.04 gcc + clang build, smoke test under `jackd --no-realtime -d dummy` (12 runs per compiler, rc 124 = pass), gdb backtrace on failure, actions pinned to SHAs. CI found F29 (vocoder crash: JACK cyclesize 0 at module creation) → fixed d8da272.
  - PR #4 docs merged (master 3e79a63).
- Branch fix/followups (0f68e70, not pushed): Spec S17–S20, F30
  - S17 vocoder rebuilds FFT state (GUI thread, QTimer 250 ms, swap under rtMutex) when JACK buffer size changes
  - S18/F30 --nogui fixed (was SIGSEGV); without GUI SIGTERM/SIGINT close + quit
  - S19 starter title "example_basic_vcf.ams (starter, unsaved)"
  - S20 .github/workflows/sanitize.yml (workflow_dispatch + weekly): ASan+UBSan smoke + jack_bufsize change
- Merged branches deleted.

## Where work stopped
- Follow-ups done and tested locally (T53, T54 PASS; gcc, clang, ASan+UBSan). Crosscheck Spec S17–S20 vs code: match.

## Next steps
1. User pushes fix/followups, opens PR (text tmp/pr/pr5-followups.md). `build` runs on the PR.
2. After merge (or on the branch): Actions → sanitize → Run workflow (T56). Risk: package jack-example-tools (jack_bufsize) name on ubuntu-24.04 not verified; host is 26.04.
3. Manual: T55 title, plus older T50, T15, T18, T19, T22, T39, T30–T32, T36.
4. Open follow-ups (Plan): translations, vocoder Bins/Channel slider max from start size, Qt6, M-items.

## Open decisions (user)
- More follow-ups or stop here.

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
- Vocoder buffer test locally: `pw-metadata -n settings 0 clock.force-quantum N` changes desktop audio globally; reset with 0.
- Tests with auto-connect play through the real speakers; use --no-autoconnect for silent runs.
- Max 2 parallel build jobs. Set HOME to a temp dir when running ams.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F29 last)
3. `.github/workflows/build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
