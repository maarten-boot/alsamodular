# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-17, after crosscheck #3. Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Pushed up to b0180bc. Local, waiting for push: c826b0f (F13), 9bffbf3 (F22–F25, F27, F28) + docs commits
  (2961de3, 068cd45, ee71c65, ccad978, crosscheck #3 commit).
- Fixed: F1–F11, F13–F25, F27, F28, B1, B2. F12 closed, no change (intended). Findings.md has the commit for each.
- Crosscheck #3: clean gcc/clang rebuilds rc 0; unique warnings vs baseline gcc 14→12, clang 139→122, none new;
  analyzer on changed files only pre-existing M7 dead stores. ASan/UBSan run over all demos + testdata: only F26 left.
- S1–S11 met, except manual GUI/listen checks and F26 (deferred).

## Where work stopped
- All agreed fixes done and committed. Nothing half-done.
- Open: F26 (deferred by user), B3, B4 (Qt6, later), B5, M1–M12 (cleanup).

## Next steps
1. Ask user to push.
2. Manual checks by user: GUI T15 (F1 seq combo), T18 (F7 middle-drag text edit), T19 (F8 colour file port font),
   T22 (F11 scope Trigger tab = Continuous); listen: vocoder_1 (F25 freq shift now reaches pitch shift, F27
   fractional Bins/Channel truncated), v8_seq_demo_2/3 aux outs (F28 hold when state not ours).
3. F26 when user wants: `Function::updateFunction()` (src/function.cpp:87) body is commented out → `f` never filled;
   plan: rebuild `f[0/1][index][1..pointCount]` + sentinels ±1e30 from `point[index][..]` (tFunction x/y) on each
   point change and at load; verify with example_function under UBSan (T31).
4. Ask user: B3 / JACK session API removal in scope? M-items cleanup?

## Open decisions (user)
- F26 timing/design. B3 scope. Cleanup (M-items) scope. Qt6: later.

## How to build / test
- Build dirs (old session scratchpad, may be wiped on reboot): `/tmp/claude-1000/s/150068903309/scratchpad/b-gcc`, `.../b-clang`
  (baseline `build.log`, crosscheck #2 `rebuild2.log`, crosscheck #3 `rebuild3.log`).
- Sanitizer build: `/tmp/claude-1000/s/359239425196/scratchpad/b-asan`, run script `asan-run.sh` next to it
  (all demos + testdata, 8 s each, ~25 min; logs to `asan-run/`).
  Recreate: `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr" LDFLAGS="-fsanitize=address,undefined"`.
- Fresh build: `autoreconf -i` in repo (generated files are gitignored), then in a build dir
  `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -Wall -Wextra ..."` and `make -j2`.
  For compile_commands.json: `/usr/lib/llvm-21/bin/intercept-build make -j2`.
- `make -C src update-translations` refreshes .ts (maintainer only; rewrites tracked files).
- Analyzer one file: `/tmp/claude-1000/s/150068903309/scratchpad/analyze1.sh <file.cpp>`; full: `analyze-build --cdb compile_commands.json -o scan-report`.
- clang-tidy: `run-clang-tidy-21 -p <build> -j 2 -checks='-*,bugprone-*,clang-analyzer-*,cert-*,performance-*' 'alsamodular-ams/src/'`
- Warning diff: strip `:line:col:` from `file:line:col: warning: ...`, `LC_ALL=C sort -u`, `comm` old vs new.
- Runtime (headless): `HOME=<tmpdir> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = ran OK.
- Test patches: `docs/planning/testdata/`, `demos/`; cases in `Tests.md`.

## Gotchas
- Host rule: max 2 parallel build jobs (`make -j2`).
- In shell loops print rc as `make ...; rc=$?; echo rc=$rc` — `echo "$(cmd) rc=$?"` reports the substitution's rc.
- Makefile.am changes need `autoreconf -i` (Makefile.in not tracked); it leaves `configure~` — delete it.
- PipeWire JACK returns -95 for session callback registration: expected, not a bug.
- App with a patch needing a missing LADSPA plugin blocks on a modal dialog under offscreen; SIGINT ignored → `timeout -k`.
- Set HOME to a temp dir when running ams so it does not write the user's real config.
- Quit path: `~MainWindow` calls `clearConfig()` (modules only get deleteLater, never run) → `~ModularSynth` deletes all Module children (F22).
- Sanitizers: JACK RT-thread errors hang the symbolizer → `ASAN_OPTIONS=symbolize=0`, then
  `llvm-symbolizer --obj=<ams> --relative-address` offline. With ASAN and UBSAN log_path both set, ASan reports land in the UBSAN file.
  Under ASan most runs need SIGKILL after SIGTERM (slow teardown); normal builds quit fine.
- `-j2` build logs can interleave two warnings on one line → false "new" entries in warning diff.
- Findings line numbers for F1–F21 refer to baseline 3ad732a; files shifted since.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Findings.md`
3. `docs/planning/Plan.md`, `Spec.md`, `Tests.md`
4. For F26: `src/function.cpp` (updateFunction ~87), `src/function.h`, `src/m_function.cpp` (generateCycle ~88)
