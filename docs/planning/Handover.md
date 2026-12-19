# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-19, written for after merge of test/ubsan-demos and test/ubsan-notes (from master 0e2f45f). Overwrite on each crosscheck.

## Current state
- master 0e2f45f = PR #1–#21 merged. Two branches stacked on it: test/ubsan-demos (04b24e3: T68 sweep, F34/S31 VC Panning, PR #21 CI ids in T67; pushed, PR not yet open) and test/ubsan-notes on top (F35/S32 Bit Grinder counter per voice, F36/S33 mono note list, T69–T71). Merge in that order (merge commits, not squash). CI green on master, no releases.
- T69: UBSan sweep with MIDI notes (testdata/mkmidi.py + run1.sh, aplaymidi into "ams_N Midi:0"), 101 demos at poly 1 and 8: only finding notelist.cpp (F36), fixed. F36 was real memory corruption + possible endless loop in "All voices off" (audio thread).
- F37 open: user reports ams ends after some wrong mouse click (not reproducible); no core dump on host. Planned with Qt6 port (B4) or when a backtrace exists.
- T68: UBSan (+float-divide-by-zero, float-cast-overflow) over all 101 demos, 6 s each, no MIDI notes: only finding m_vcpanning.cpp:37 2/(poly-1) at poly 1, fixed (q = 0, q unused at poly 1).
- F33 fix (PR #21): src/m_bitgrind.cpp clamps active bits to 1..26 and the input to ±64 V (as float, NaN-safe) before the int conversion and shifts; sval calloc, samplecounter = 0. In range bit-identical (T67). Not fixed: samplecounter shared by all poly voices (sound change, ask user).
- F32 fix (PR #20): src/midicontrollable.cpp MidiControllableFloat::setValRT clamps to the module's min..max (toFloat + clamp helpers); setNewMin/setNewMax clamp the user range too. src/modularsynth.cpp FSlider load warns when the value moved by more than one slider step ((1+|v|)/SLIDER_SCALE). Bug shown: Delay module, delay 100000 → master SIGSEGV.
- Earlier: F31 (PR #18) MidiControllable<t>::setValRT clamps int sliders, LADSPA int sliders, check boxes, combos.
- Test shim: docs/planning/testdata/dialog-shim.cpp (T62 colors, T64–T66 T_ACTION=saveas).
- User test build: ./tmp/testing/ (ams = F31 code, slider-range-test.ams, README); not updated for F32. Its demos path points to an old scratchpad (session 928287099077).
- Remote branches: user deletes merged ones. User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- No code work in progress after both branches merge.
- CI run ids not yet recorded: test/ubsan-demos PR → T68, test/ubsan-notes PR → T69, plus master after each merge; put them in Tests.md on the next branch (`gh run list -b <branch>`).

## Next steps
1. Record CI ids for test/ubsan-demos (T68) and test/ubsan-notes (T69) on the next branch.
2. Manual tests (user): T65 GUI (./tmp/testing), T50, T55, T57 GUI, T15, T18, T19, T22, T39, listen T30–T32, T36 (Tests.md).
3. Deferred, only on user request: Qt6 (B4), .ts translations (new strings in S24/S25/S27/S28/S29), M3, M4, M12. Rest of M9/M11 = no effect.
4. F37 GUI crash: ask user for a backtrace (run `gdb -ex run --args ams …` or enable core dumps: `ulimit -c unlimited`, Ubuntu apport off or /var/crash); otherwise during Qt6 port review mouse handlers (port/cable drag, context menus, module delete while dragging).

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Pick next item (manual tests or a deferred M-item).

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch: `/tmp/claude-1000/s/697557907097/scratchpad/{b,inst}` (gcc -Wall -Wextra; b built with fix/bitgrind-shift code, inst installed before it = PR #20 code), `t66/` (shim.so, delay*.ams), `bu`/`instu` (full UBSan build, test/ubsan-demos code), `tbg/` (Bit Grinder patches, eq.cpp), `ubd/` (T68 demo logs), `ubn/` (T69: notes.mid, run1.sh, p1/ p8/ fix/ logs), `nl/` (T70 old/new NoteList). Older: `/tmp/claude-1000/s/928287099077/scratchpad/inst` (master 745a9c3, before F32, for comparison), `instm` (b104f5b, before F31), `t65/`. Older scratch dirs are gone. Fake HW MIDI keyboard source: see `git show 9801524:docs/planning/Handover.md`.
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- JACK: no jackd in Claude's shell; ams restarts itself under pw-jack (S14a) and gets JACK from PipeWire (T65). If that fails, ams still loads/saves patches, timeout then gives rc 137 instead of 124.
- clang-tidy single file needs config.h: configure a build dir, add `-I<build>/src` (T63).
- Dialog tests without GUI clicks: LD_PRELOAD shim testdata/dialog-shim.cpp (T62, T64, T65) replaces QFileDialog/QMessageBox statics and invokes the slots via Q_COREAPP_STARTUP_FUNCTION + QTimer.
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
2. `docs/planning/Plan.md` (Next steps), `Tests.md` (T50 manual), `Findings.md` (F37 last, M rows)
3. `src/notelist.cpp`, `src/m_vcpanning.cpp`, `src/m_bitgrind.cpp`, `src/midicontrollable.h`/`.cpp` (setValRT, MidiControllableFloat), `.clang-format`, `.github/workflows/format.yml`, `build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
