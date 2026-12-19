# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-19, written for after merge of fix/m10-vcdelay (from master 51a14c7). Overwrite o## Current state
- master 51a14c7 = PR #1–#15 merged; fix/m10-vcdelay (M10, S26, T63 PASS) is the next PR. CI green, no releases.
- M10: src/m_vcdelay.cpp VCDELAY_MAX_TAP constant, no sound change.
- Remote branches: user deletes merged ones. User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- No code work in progress after fix/m10-vcdelay merges.
- CI run ids of the fix/m10-vcdelay PR (format, build, master after merge) are not yet recorded: put them in Tests.md T63 on the next branch.

## Next steps
1. Record fix/m10-vcdelay CI ids in T63 on the next branch (with other work, or a final docs branch).
2. Manual tests (user): T50, T55, T57 GUI, T15, T18, T19, T22, T39, listen T30–T32, T36 (Tests.md).
3. Deferred, only on user request: Qt6 (B4), .ts translations (new strings in S24/S25), M3, M4, M11, M12 (M11 sized in Plan.md). Rest of M9 = debug fprintf/glob, no effect.

f/glob, no effect.

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Pick next item (manual tests or a deferred M-item).

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Older scratch: `/tmp/claude-1000/s/609666866767/scratchpad/{b,inst}` (gcc), older `/tmp/claude-1000/s/593574920676/scratchpad/{b-gcc,b-clang,inst}`, fake HW MIDI keyboard `.../scratchpad/tools/fakekbd <secs>` (plays notes on real speakers if ams is connected).
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- clang-tidy single file needs config.h: configure a build dir, add `-I<build>/src` (T63).
- Color dialog test without GUI clicks: LD_PRELOAD shim (T62) replaces QFileDialog/QMessageBox statics and invokes the slots via Q_COREAPP_STARTUP_FUNCTION + QTimer.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- Workflow rule (user, 2026-12-19): a branch is complete (code + all docs + Handover in post-merge form) BEFORE asking for push + PR. Then one push, one PR, one merge. No commits after the ask. CI run ids of a merged PR go into the docs of the next branch.
- Code style: `git clang-format master` on changed lines only; never format whole files (S22). CI `format` checks the same with clang-format 21.1.8 (S23); a newer local clang-format may differ.
- User cannot see Claude's /tmp: give paths under `./tmp/`, relative to repo root.
- CI step shell is `bash -e`: catch expected non-zero exit codes (`|| rc=$?`).
- Runner: no /dev/snd/seq (ams warns, runs on), no realtime (jackd --no-realtime).
- Host: PipeWire + pipewire-jack, no pipewire-alsa (`pulse` pcm used by the desktop backend). First ams instance is ams_1 (prefs ams_1.cfg).
- Vocoder buffer test locally: `pw-metadata -n settings 0 clock.force-quantum N` changes desktop audio globally; reset with 0.
- Tests with auto-connect play through the real speakers; use --no-autoconnect for silent runs.
- Max 2 parallel build jobs. Set HOME to a temp dir when running ams.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F29 last, M rows)
3. `.clang-format`, `.github/workflows/format.yml`, `build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
