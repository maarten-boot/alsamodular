# Handover — AMS static analysis & bug fixing

Snapshot 2026-12-17, after crosscheck #6. Overwrite on each crosscheck.

## Current state
- Repo: github.com/maarten-boot/alsamodular, branch `analysis/static-check` (dev branch, from master 3ad732a).
- User pushes; Claude only commits locally and reads GitHub with `gh`.
- Pushed up to 2547e05. Local, waiting for push: crosscheck #6 docs commit.
- Fixed: F1–F11, F13–F28, B1, B2, B3, B5, M1, M2, M5, M6, M7. F12 closed, no change (intended). Findings.md has the commit for each.
- User decisions 2026-12-17: JACK session API kept; M3, M4, M8–M12 not now; Qt6 (B4) later.
- Crosscheck #6 (after c368de6): clean gcc/clang rebuilds `-O1 -g -Wall -Wextra` rc 0, 2 .qm; no new warnings vs baseline;
  remaining per compiler only 3 `-Wdeprecated-declarations` for JACK session API (synthdata.cpp, accepted).
  Analyzer 0 on M7 files; headless demos rc 124.
- S1–S11 met, except manual GUI/listen checks. S7 note: c368de6 groups B5 + M-items as one cleanup category.

## Where work stopped
- Agreed scope done. Nothing half-done.
- Open (not now): B4 (Qt6), M3, M4, M8–M12.

## Next steps
1. Ask user to push.
2. Manual checks by user: GUI T15 (F1 seq combo), T18 (F7 middle-drag text edit), T19 (F8 colour file port font),
   T22 (F11 scope Trigger tab = Continuous), T39 (shortcuts Ctrl+N/O/D/I/S/Q/B/H); listen: vocoder_1 (F25, F27),
   v8_seq_demo_2/3 aux outs (F28), example_function (F26).
3. With LADSPA plugins installed: CPU load on reverb tails (T36, B3 FTZ/DAZ).
4. Possible wrap-up: PR analysis/static-check → master (user decides), or more M-items / Qt6.

## Open decisions (user)
- Silence JACK session deprecation warnings or leave them? PR to master when? Qt6 later.

## How to build / test
- Build dirs (scratchpads, may be wiped on reboot):
  gcc `/tmp/claude-1000/s/575393948094/scratchpad/b-gcc` (`full.log` = crosscheck #6),
  clang `/tmp/claude-1000/s/359239425196/scratchpad/fresh-clang` (compile_commands.json; crosscheck #6 log
  `/tmp/claude-1000/s/575393948094/scratchpad/clang-full.log`). Original baseline logs: `/tmp/claude-1000/s/150068903309/scratchpad/b-{gcc,clang}/build.log`
  (that b-clang used extra warning flags; compare like with like).
- Sanitizer build: `/tmp/claude-1000/s/359239425196/scratchpad/b-asan`, run script `asan-run.sh` next to it
  (all demos + testdata, 8 s each + 10 s kill grace, ~20 min; logs to `asan-run/`).
  Recreate: `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr" LDFLAGS="-fsanitize=address,undefined"`.
- Fresh build: `autoreconf -i` in repo (generated files are gitignored), then in a build dir
  `<repo>/configure CXX=clang++ CC=clang CXXFLAGS="-O1 -g -Wall -Wextra"` and `make -j2`.
  For compile_commands.json: `/usr/lib/llvm-21/bin/intercept-build make -j2`.
- `make -C src update-translations` refreshes .ts (maintainer only; rewrites tracked files).
- Analyzer one file: `/tmp/claude-1000/s/359239425196/scratchpad/analyze1.sh <file.cpp>` (uses `fresh-clang/` compile DB); full: `analyze-build --cdb compile_commands.json -o scan-report`.
- clang-tidy: `run-clang-tidy-21 -p <build> -j 2 -checks='-*,bugprone-*,clang-analyzer-*,cert-*,performance-*' 'alsamodular-ams/src/'`
- Warning diff: strip `:line:col:` from `file:line:col: warning: ...`, `LC_ALL=C sort -u`, `comm` old vs new.
- Runtime (headless): `HOME=<tmpdir> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = ran OK.
- Test patches: `docs/planning/testdata/`, `demos/`; cases in `Tests.md`.

## Gotchas
- Host rule: max 2 parallel build jobs (`make -j2`).
- In shell loops print rc as `make ...; rc=$?; echo rc=$rc` — `echo "$(cmd) rc=$?"` reports the substitution's rc.
- configure.ac/Makefile.am changes need `autoreconf -i`, and a `make clean` in each build dir (Makefile.in not tracked); it leaves `configure~` — delete it.
- PipeWire JACK returns -95 for session callback registration: expected, not a bug.
- Patch needing a missing LADSPA plugin blocks on a modal dialog under offscreen → rc 137 with `timeout -k` (e.g. demos/bass.ams, mvclpf24). Not a regression.
- Set HOME to a temp dir when running ams so it does not write the user's real config.
- Quit path: `~MainWindow` calls `clearConfig()` → `~ModularSynth` deletes all Module children (F22).
- Sanitizers: JACK RT-thread errors hang the symbolizer → `ASAN_OPTIONS=symbolize=0`, then
  `llvm-symbolizer --obj=<ams> --relative-address` offline. With ASAN and UBSAN log_path both set, ASan reports land in the UBSAN file.
  Under ASan most runs need SIGKILL after SIGTERM (slow teardown); normal builds quit fine.
- `-j2` build logs can interleave two warnings on one line → false "new" entries in warning diff.
- In Python re.sub replacements write `\g<1>` not `\1` before digits (`\115` = "M"; broke Plan.md once).
- Findings line numbers for F1–F21 and M-items refer to baseline 3ad732a; files shifted since.

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Findings.md`
3. `docs/planning/Plan.md`, `Spec.md`, `Tests.md`
