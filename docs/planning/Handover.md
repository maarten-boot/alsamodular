# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-18, branch fix/cli-args (docs/open-items + M8 fix, from master fc6ea62). Overwrite on each crosscheck.

## Current state
- master fc6ea62 = PR #1–#11 merged (analysis F1–F30, auto-connect S12–S16, CI build + sanitize, S17–S21, S22 .clang-format, S23 format CI, T60 docs). CI green, no releases.
- Remote has only master. Branch fix/cli-args (local, not pushed) = docs/open-items (Plan.md next steps refreshed) + M8 fix (S24, T61 PASS): numeric CLI options range-checked, `ams -y 200` crashed before. Local docs/open-items is contained in it.
- User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- M8 done, waiting for PR. Open items listed in Plan.md "Next steps".

## Next steps
1. User pushes fix/cli-args, PR, merge (CI: build + format run). Push docs commits BEFORE merging a PR. Then delete local docs/open-items.
2. Manual tests (user): T50, T55, T57 GUI, T15, T18, T19, T22, T39, listen T30–T32, T36 (Tests.md).
3. Deferred, only on user request: Qt6 (B4), .ts translations, M3, M4, M9–M12 (M11 sized in Plan.md).

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Pick next item (manual tests or a deferred M-item).

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch build (may vanish): `/tmp/claude-1000/s/064102100764/scratchpad/{b,inst}` (gcc, fix/cli-args). Older: `/tmp/claude-1000/s/609666866767/scratchpad/{b,inst}` (gcc), older `/tmp/claude-1000/s/593574920676/scratchpad/{b-gcc,b-clang,inst}`, fake HW MIDI keyboard `.../scratchpad/tools/fakekbd <secs>` (plays notes on real speakers if ams is connected).
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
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
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F29 last)
3. `.clang-format`, `.github/workflows/format.yml`, `build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
