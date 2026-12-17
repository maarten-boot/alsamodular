# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-17, after cleanup c368de6 (crosscheck #6 not yet done). Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Pushed up to 115d808. Local, waiting for push: c368de6 (cleanup) + docs commit.
- Fixed: F1–F11, F13–F28, B1, B2, B3 (174e849, after crosscheck #4: no -ffast-math, FTZ/DAZ per audio thread, $host_cpu). F12 closed, no change (intended). Findings.md has the commit for each.
- Crosscheck #5 (after B3): fresh out-of-tree gcc/clang configure + build OK (no -ffast-math, 2 .qm); warnings unchanged
  vs crosscheck #4 (gcc 14→11, clang 138→121 unique vs baseline); full analyzer on fresh compile DB = baseline minus
  F2/F3, no new; full ASan/UBSan run (107 patches) without -ffast-math: no reports.
- c368de6: B5 (<complex>), M1 (QKeySequence("Ctrl+X")), M2, M5, M6, M7. gcc/clang: warnings only removed, none new;
  analyzer 0 on M7 files; headless demos rc 124. Fresh gcc build dir: `/tmp/claude-1000/s/575393948094/scratchpad/b-gcc`.
- User decisions 2026-12-17: JACK session API keep; M3, M4, M8–M12 not now; Qt6 (B4) later.
- S1–S11 met, except manual GUI/listen checks.

## Where work stopped
- All findings F1–F28 fixed or closed. Nothing half-done.
- Open: B4 (Qt6, later), M3, M4, M8–M12 (not now, user).

## Next steps
1. Ask user to push.
2. Manual checks by user: GUI T15 (F1 seq combo), T18 (F7 middle-drag text edit), T19 (F8 colour file port font),
   T22 (F11 scope Trigger tab = Continuous); listen: vocoder_1 (F25 freq shift now reaches pitch shift, F27
   fractional Bins/Channel truncated), v8_seq_demo_2/3 aux outs (F28 hold when state not ours),
   example_function (F26 outputs follow drawn curves; "Linear" mode = identity).
3. Crosscheck #6 after c368de6 (Spec/Plan/code), then Handover.
4. Manual: GUI shortcuts Ctrl+N/O/D/I/S/Q/B/H (T39).
5. With LADSPA plugins installed: check CPU load on reverb tails (T36, B3 FTZ/DAZ).

## Open decisions (user)
- None pending. Qt6: later. Remaining M-items only if user asks.

## How to build / test
- Build dirs (old session scratchpad, may be wiped on reboot): `/tmp/claude-1000/s/150068903309/scratchpad/b-gcc`, `.../b-clang`
  (baseline `build.log`, crosscheck #2 `rebuild2.log`, crosscheck #3 `rebuild3.log`).
- Sanitizer build: `/tmp/claude-1000/s/359239425196/scratchpad/b-asan`, run script `asan-run.sh` next to it
  (all demos + testdata, 8 s each + 10 s kill grace, ~20 min; logs to `asan-run/`).
  Recreate: `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr" LDFLAGS="-fsanitize=address,undefined"`.
- Fresh build: `autoreconf -i` in repo (generated files are gitignored), then in a build dir
  `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -Wall -Wextra ..."` and `make -j2`.
  For compile_commands.json: `/usr/lib/llvm-21/bin/intercept-build make -j2`.
- `make -C src update-translations` refreshes .ts (maintainer only; rewrites tracked files).
- Analyzer one file: `/tmp/claude-1000/s/359239425196/scratchpad/analyze1.sh <file.cpp>` (uses the fresh post-B3 compile DB in `fresh-clang/`; the old b-clang DB still has -ffast-math); full: `analyze-build --cdb compile_commands.json -o scan-report`.
- clang-tidy: `run-clang-tidy-21 -p <build> -j 2 -checks='-*,bugprone-*,clang-analyzer-*,cert-*,performance-*' 'alsamodular-ams/src/'`
- Warning diff: strip `:line:col:` from `file:line:col: warning: ...`, `LC_ALL=C sort -u`, `comm` old vs new.
- Runtime (headless): `HOME=<tmpdir> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = ran OK.
- Test patches: `docs/planning/testdata/`, `demos/`; cases in `Tests.md`.

## Gotchas
- Host rule: max 2 parallel build jobs (`make -j2`).
- In shell loops print rc as `make ...; rc=$?; echo rc=$rc` — `echo "$(cmd) rc=$?"` reports the substitution's rc.
- configure.ac/Makefile.am changes need `autoreconf -i`, and a `make clean` in each build dir (objects do not depend on the flags) (Makefile.in not tracked); it leaves `configure~` — delete it.
- PipeWire JACK returns -95 for session callback registration: expected, not a bug.
- App with a patch needing a missing LADSPA plugin blocks on a modal dialog under offscreen; SIGINT ignored → `timeout -k`.
- Set HOME to a temp dir when running ams so it does not write the user's real config.
- Quit path: `~MainWindow` calls `clearConfig()` (modules only get deleteLater, never run) → `~ModularSynth` deletes all Module children (F22).
- Sanitizers: JACK RT-thread errors hang the symbolizer → `ASAN_OPTIONS=symbolize=0`, then
  `llvm-symbolizer --obj=<ams> --relative-address` offline. With ASAN and UBSAN log_path both set, ASan reports land in the UBSAN file.
  Under ASan most runs need SIGKILL after SIGTERM (slow teardown); normal builds quit fine.
- `-j2` build logs can interleave two warnings on one line → false "new" entries in warning diff.
- In Python re.sub replacements write `\g<1>` not `\1` before digits (`\115` = "M"; broke Plan.md once).
- Findings line numbers for F1–F21 refer to baseline 3ad732a; files shifted since.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Findings.md`
3. `docs/planning/Plan.md`, `Spec.md`, `Tests.md`
