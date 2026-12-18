# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, branch style/clang-format (rebased on master 5d27871). Overwrite on each crosscheck.

## Current state
- master 5d27871 = PR #1–#8 merged (analysis F1–F30, auto-connect S12–S16, CI build.yml + sanitize.yml, S17–S21; S21 = vocoder Bins/Channel slider max 999). CI green, no releases.
- Branch style/clang-format (local, not pushed): 47de117 `.clang-format` (S22, T58 PASS), 2597034 T57 CI result (cherry-picked; 26565d6 missed the PR #8 merge). PR text: `tmp/pr/style-clang-format.md`.
- User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- S22 done, rebased, waiting for user push + PR. Only .clang-format + docs change: build CI runs, sanitize does not (paths filter).

## Next steps
1. User pushes style/clang-format, opens PR; check `gh run list`.
2. Optional (Plan): CI check `git clang-format --diff` on PR changed lines.
3. Manual: T57 GUI part, T55, older T50, T15, T18, T19, T22, T39, T30–T32, T36 (Tests.md).
4. Remaining follow-ups: .ts translations (out of scope so far), Qt6 (B4, later), M3, M4, M8–M12 (not now).

## Open decisions (user)
- CI format check yes/no. Delete merged branches (fix/followups, fix/vocoder-slider; local + remote)?

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch builds (may vanish): `/tmp/claude-1000/s/609666866767/scratchpad/{b,inst}` (gcc), older `/tmp/claude-1000/s/593574920676/scratchpad/{b-gcc,b-clang,inst}`, fake HW MIDI keyboard `.../scratchpad/tools/fakekbd <secs>` (plays notes on real speakers if ams is connected).
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- Code style: `git clang-format master` on changed lines only; never format whole files (S22).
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
3. `.clang-format`, `.github/workflows/build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
