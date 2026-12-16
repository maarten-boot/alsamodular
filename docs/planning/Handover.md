# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-16, after crosscheck #1. Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Commits on branch: 93989b6 docs, a7bba16 F1, e5ecfe9 F2/F3, 9fdb07f F4/F5/F14–F21, + crosscheck docs commit.
  Pushed up to 93989b6; the rest waits for the user to push.
- All analysis done (gcc, clang, clang analyzer, clang-tidy). Results in `Findings.md`.

## Where work stopped
- Fixed: F1–F5, F14–F21 (crash/UB + patch loader).
- Open: F6, F7, F8 (logic, next up), F9–F11, F12/F13 (verify intent), B1–B5 (build), M1–M12 (cleanup).

## Next steps
1. F6 `src/intmidislider.cpp:7` → `this->componentType = componentType;`
2. F7 `src/textedit.cpp` mousePress/ReleaseEvent: add `break;` after `ev->accept();`
3. F8 `src/modularsynth.cpp` colour-file load: `CF_PORTFONTCOLOR` → `colorPortFont`; check the "some defaults" line after fclose that copies module font into port font
4. F9, F10, F11 (ask user about F11 intent)
5. Ask about B1/B2 (Makefile.am) and Qt6 scope

## Open decisions (user)
- Qt6 port in scope? Build-system cleanup in scope?
- F11 scopescreen intended defaults.

## How to build / test
- Build dirs (scratchpad, may be wiped on reboot): `/tmp/claude-1000/s/150068903309/scratchpad/b-gcc`, `.../b-clang`.
- Recreate: `mkdir b-x && cd b-x && <repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -Wall -Wextra ..." && mkdir -p src/translations && /usr/lib/llvm-21/bin/intercept-build make -j2`
- Incremental: `make -j2 -C src ams` (NOT plain `make`: B2 reruns lupdate and fails).
- Analyzer one file: `scratchpad/analyze1.sh <file.cpp>`; full: `analyze-build --cdb compile_commands.json -o scan-report` (no -j option).
- clang-tidy: `run-clang-tidy-21 -p <build> -j 2 -checks='-*,bugprone-*,clang-analyzer-*,cert-*,performance-*,...' 'alsamodular-ams/src/'`
- Runtime (headless): `HOME=<tmpdir> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = ran OK until timeout.
- Test patches: `docs/planning/testdata/`; cases in `Tests.md` T9–T14.

## Gotchas
- Host rule: max 2 parallel build jobs (`make -j2`).
- B1: out-of-tree needs `mkdir src/translations` in build dir.
- B2: any source edit → plain `make` runs lupdate (in-tree it rewrites tracked .ts files!). Build `ams` target only.
- App with a patch needing a missing LADSPA plugin blocks on a modal dialog under offscreen; SIGINT is ignored → use `timeout -k`.
- Set HOME to a temp dir when running ams so it does not write the user's real config.
- clang `-Wnull-dereference` hits in build logs include command-line echoes; filter by `file:line:`.
- Findings line numbers refer to baseline 3ad732a.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Findings.md`
3. `docs/planning/Plan.md`, `Spec.md`, `Tests.md`
4. `src/modularsynth.cpp` `load()` (patch parser), `src/midicontrollable.h`
