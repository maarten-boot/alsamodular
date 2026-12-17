# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-17, after sanitizer fixes (no full crosscheck #3 yet). Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Pushed up to b0180bc. Local, waiting for push: c826b0f (F13), 2961de3, 068cd45 (docs), 9bffbf3 (F22–F25, F27, F28), ee71c65 (docs).
- Fixed: F1–F11, F13, F14–F25, F27, F28, B1, B2. F12 closed, no change (intended). Findings.md has the commit for each.
- Crosscheck #2: clean rebuilds, no new warnings (clang 511→489, gcc 17→13). S1–S11 met; manual GUI checks pending.

## Where work stopped
- All agreed fixes done. Nothing half-done.
- Open: F26 (deferred: Function module table `f` never filled, updateFunction body commented out), B3 (stale -march, -ffast-math), B4 (Qt6, user: later), B5, M1–M12 (cleanup).

## Next steps
0. Crosscheck #3 (Spec/Plan/code) after the sanitizer fixes; listen-test vocoder (F25 changes sound: freq shift now reaches pitch shift) and v8 sequencer aux outs (F28 hold).
1. Ask user to push, and to run manual GUI checks T15 (F1 seq combo), T18 (F7 middle-drag text edit),
   T19 (F8 colour file port font), T22 (F11 scope Trigger tab = Continuous).
2. Optional: ASan/UBSan build, load all demos + testdata headless.
3. Ask user: B3 / JACK session API removal in scope? M-items cleanup?

## Open decisions (user)
- F26 design. B3 scope. Cleanup (M-items) scope. Qt6: later.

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
- Sanitizer build: `<this session scratchpad>/b-asan` (configure CXX=clang++ CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr" LDFLAGS=same sanitizers); run script `asan-run.sh` there (all demos+testdata, 8 s each, ~25 min).
- Errors in JACK RT thread: symbolizer hangs → use ASAN_OPTIONS symbolize=0 and `llvm-symbolizer --obj=<ams> --relative-address` offline. With both ASAN/UBSAN log_path set, ASan reports land in the UBSAN file.
- Under ASan most runs need SIGKILL after SIGTERM (slow teardown); normal builds quit fine.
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
