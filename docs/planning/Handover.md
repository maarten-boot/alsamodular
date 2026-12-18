# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, after follow-ups commit 0f68e70 (branch fix/followups). Overwrite on each crosscheck.

## Current state
- master 31a5880 = PR #5 merged (Spec S17–S20, F30): vocoder FFT rebuild on JACK buffer change, --nogui fixed + clean quit, starter title, sanitize.yml.
- PR #6 open, branch fix/followups: f1b5393 (sanitize also on PRs touching sanitize.yml / src/m_vocoder.*), 8960d5d (no jack-example-tools on 24.04; jack_bufsize from jackd2), plus this docs commit. CI green: build 50377967786, sanitize 50377967820 (T56 PASS).
- Earlier: PR #1–#4 (analysis F1–F29, auto-connect S12–S16, CI build.yml). User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- All agreed follow-ups done and green in CI. Waiting for user to push this docs commit and merge PR #6.

## Next steps
1. User pushes fix/followups (docs commit), merges PR #6. After that "Run workflow" for sanitize shows in Actions (file on master).
2. Manual: T55 starter title; older T50, T15, T18, T19, T22, T39, T30–T32, T36 (Tests.md).
3. Open follow-ups (Plan): .ts translations, vocoder Bins/Channel slider max from start size, Qt6 (B4), M-items.

## Open decisions (user)
- More follow-ups or stop here. Delete branch fix/followups after merge?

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
