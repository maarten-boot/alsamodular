# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-16, after crosscheck #2. Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Pushed up to e924b65. Local, waiting for push: 078e435 (F6–F8), 6ef3b5f (F9/F10), b6245ef (F11),
  21384e1 (B1/B2), 5c06fc8 (plan), + crosscheck #2 docs commit.
- Fixed: F1–F11, F14–F21, B1, B2. Findings.md has the commit for each.
- Crosscheck #2: clean rebuilds, no new warnings (clang 511→489, gcc 17→13). S1–S11 met; manual GUI checks pending.

## Where work stopped
- All agreed fixes done. Nothing half-done.
- Open: F12, F13 (verify intent), B3 (stale -march, -ffast-math), B4 (Qt6, user: later), B5, M1–M12 (cleanup).

## Next steps
1. Ask user to push, and to run manual GUI checks T15 (F1 seq combo), T18 (F7 middle-drag text edit),
   T19 (F8 colour file port font), T22 (F11 scope Trigger tab = Continuous).
2. F12 `src/m_quantizer.cpp:215` integer `/ 12`: confirm octave floor intent (negative notes round toward 0).
3. F13 `src/synthdata.cpp:104` float loop counter: rewrite with int index? ask user.
4. Optional: ASan/UBSan build, load all demos + testdata headless.
5. Ask user: B3 / JACK session API removal in scope? M-items cleanup?

## Open decisions (user)
- F12/F13 intent. B3 scope. Cleanup (M-items) scope. Qt6: later.

## How to build / test
- Build dirs (old session scratchpad, may be wiped on reboot): `/tmp/claude-1000/s/150068903309/scratchpad/b-gcc`, `.../b-clang`
  (baseline `build.log`, crosscheck #2 `rebuild2.log`).
- Fresh build: `autoreconf -i` in repo (generated files are gitignored), then in a build dir
  `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -Wall -Wextra ..."` and `make -j2`.
  For compile_commands.json: `/usr/lib/llvm-21/bin/intercept-build make -j2`.
- Plain `make` is fine now (B1/B2 fixed). `make -C src update-translations` refreshes .ts (maintainer only; rewrites tracked files).
- Analyzer one file: `<old scratchpad>/analyze1.sh <file.cpp>`; full: `analyze-build --cdb compile_commands.json -o scan-report`.
- clang-tidy: `run-clang-tidy-21 -p <build> -j 2 -checks='-*,bugprone-*,clang-analyzer-*,cert-*,performance-*' 'alsamodular-ams/src/'`
- Warning diff: strip `:line:col:` from `file:line:col: warning: ...`, `LC_ALL=C sort -u`, `comm` old vs new.
- Runtime (headless): `HOME=<tmpdir> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = ran OK.
- Test patches: `docs/planning/testdata/`; cases in `Tests.md`.

## Gotchas
- Host rule: max 2 parallel build jobs (`make -j2`).
- Makefile.am changes need `autoreconf -i` (Makefile.in not tracked); it leaves `configure~` — delete it.
- PipeWire JACK returns -95 for session callback registration: expected, not a bug.
- App with a patch needing a missing LADSPA plugin blocks on a modal dialog under offscreen; SIGINT ignored → `timeout -k`.
- Set HOME to a temp dir when running ams so it does not write the user's real config.
- Findings line numbers refer to baseline 3ad732a; modularsynth.cpp/synthdata.cpp shifted since.
- Analyzer still reports dead stores in modularsynth.cpp (M7, pre-existing).

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Findings.md`
3. `docs/planning/Plan.md`, `Spec.md`, `Tests.md`
4. `src/m_quantizer.cpp` ~215, `src/synthdata.cpp` ~100 (F12/F13)
