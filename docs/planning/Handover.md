# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-19, written for after merge of docs/crosscheck-f36 (from master 0af7058). Overwrite on each crosscheck.

## Current state
- master 0af7058 = PR #1–#23 merged; docs/crosscheck-f36 (crosscheck after PR #23, CI ids of #22/#23 in T68/T69, docs only) is the next PR. CI green, no releases, no artifacts > 14 days.
- Crosscheck 2026-12-19 (2nd): Spec S1–S33 each traced to a test (S14 via S14a/S14c); S29–S33 spot-checked in code (midicontrollable.cpp clamp, modularsynth.cpp FSlider warning, m_bitgrind.cpp clamps + per-voice counter, m_vcpanning.cpp q, notelist.cpp unlink). Findings F34–F36 status → PR #22/#23. Plan done items 41–43.
- Fixed today after F31: F32 float sliders (PR #20), F33 Bit Grinder UB (PR #21), F34 VC Panning poly 1 (PR #22, UBSan sweep T68), F35 Bit Grinder per-voice counter + F36 mono note list memory corruption (PR #23, sweep with MIDI notes T69).
- F37 open: user reports ams ends after some wrong mouse click (not reproducible). Tool for the user: ./tmp/ams-gdb.sh (copy in testdata/ams-gdb.sh; it writes its log next to itself) <ams> [opts] [patch] runs ams under gdb (via pw-jack) and keeps ./tmp/ams-crash-<time>.log with all thread backtraces on a crash. Alternative: apport with ~/.config/apport/settings `[main] unpackaged=true` + `ulimit -c unlimited`, then apport-unpack + gdb.
- Test helpers in docs/planning/testdata/: dialog-shim.cpp (T62, T64–T66), mkmidi.py + run1.sh (T69), notelist-test.cpp (T70), bitgrind-counter-sim.cpp (T71).
- User test build: ./tmp/testing/ (F31 code, old); not updated since.
- Remote branches: user deletes merged ones (fix/fslider-range, fix/bitgrind-shift, test/ubsan-demos, test/ubsan-notes still on origin). User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- No code work in progress after docs/crosscheck-f36 merges.
- CI run ids of the docs/crosscheck-f36 PR (build, master after merge) not yet recorded: put them in Tests.md T69 on the next branch (`gh run list -b docs/crosscheck-f36`).

## Next steps
1. Record docs/crosscheck-f36 CI ids on the next branch.
2. F37: wait for a crash log from the user (./tmp/ams-gdb.sh), then fix; else review GUI mouse handlers during the Qt6 port.
3. Manual tests (user): T65 GUI (./tmp/testing), T50, T55, T57 GUI, T15, T18, T19, T22, T39, listen T30–T32, T36 (Tests.md).
4. Deferred, only on user request: Qt6 (B4, include F37), .ts translations (new strings S24/S25/S27–S29), M3, M4, M12. Rest of M9/M11 = no effect.

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Pick next item (F37 once a crash log exists, manual tests, or a deferred item).

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch: `/tmp/claude-1000/s/697557907097/scratchpad/{b,inst}` (gcc -Wall -Wextra; b built with master 0af7058 code, inst installed = PR #20 code), `bu`/`instu` (full UBSan build, master 0af7058 code), `tbg/` (Bit Grinder patches a-shift/b-zero/c-big .ams), `ubn/` (notes.mid, run1.sh), `nl/` (T70 old/new NoteList). Scratch can be cleared by a reboot; test scripts are in testdata/. Older: `/tmp/claude-1000/s/928287099077/scratchpad/inst` (master 745a9c3, before F32, for comparison), `instm` (b104f5b, before F31), `t65/`. Older scratch dirs are gone. Fake HW MIDI keyboard source: see `git show 9801524:docs/planning/Handover.md`.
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
