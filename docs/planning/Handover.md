# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-21, written for after merge of feature/builtin-keyboard (from master 1e5375e). Overwrite on each crosscheck.

## Current state
- master 1e5375e = PR #1–#25 merged (Qt6 step 1 = #25). feature/builtin-keyboard (S35, T75–T79) is the next PR. CI green, no releases, no artifacts > 14 days.
- Built-in keyboard (S35): src/pianokeyboard.h/.cpp (PianoKeyboard widget + KeyboardPanel with controls and its own ALSA seq client "<name> Keyboard", port "keyboard", connected to "<name> Midi:ams in"), MainWindow::createKeyboard() after go() (not with --nogui), View → Keyboard (Ctrl+K), pref ShowKeyboard. No audio-thread changes: notes arrive through readAlsaMidiEvents like any MIDI source.
- User's "no sound" (2026-12-21, ./tmp/ams-diag.sh log): ams audio OK (Bluetooth default sink), VMPK not connected (software source, S13) and playing its built-in synth. Fix on the user side: VMPK MIDI OUT driver ALSA → ams_1 Midi:ams in. The user's machine is a different host (logs come via the shared repo ./tmp).
- Qt6: step 1 merged (S34); step 2 open (Plan 45).
- F37 open (GUI crash on some mouse click): ./tmp/ams-gdb.sh for a backtrace.
- Test helpers in docs/planning/testdata/: dialog-shim.cpp, mkmidi.py + run1.sh, notelist-test.cpp, bitgrind-counter-sim.cpp, quoted-rx-test.cpp (T72), scope-grab-shim.cpp (T73), keyboard-shim.cpp (T75–T76).
- User test build: ./tmp/testing/ (F31 code, old; user ran ams from there on 2026-12-21). Offer a fresh build with the keyboard for T79.
- Remote branches: user deletes merged ones. User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- No code work in progress after feature/builtin-keyboard merges.
- CI run ids of the feature/builtin-keyboard PR (format, build, master after merge) not yet recorded: put them in Tests.md T78 on the next branch (`gh run list -b feature/builtin-keyboard`).

## Next steps
1. Record feature/builtin-keyboard CI ids (T78) on the next branch.
2. Fresh user test build in ./tmp/testing/ (keyboard) → user runs T79 (and T73 scope) on their machine.
3. Qt6 step 2 (Plan 45): --with-qt6, Qt6 CI job, mouse/wheel API, SIGNAL/SLOT runtime check, F37 review. Needs Qt6 dev packages (user installs system-wide).
4. F37: crash log from the user, then fix.
5. Manual tests (user): T79, T73, T65, T50, T55, T57, T15, T18, T19, T22, T39, listen T30–T32, T36.
6. Deferred, only on user request: .ts translations (new strings S24/S25/S27–S29/S35), M3, M4, M12.

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Keyboard extras later? (show notes coming in from other sources, velocity by click height, non-QWERTY layouts) — not in S35.

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch (this session): `/tmp/claude-1000/s/029524006158/scratchpad/{bd,inst}` (gcc, feature/builtin-keyboard code), `bc` (clang), `kb/` (run.sh = T75 events via aseqdump, rec.sh = T76 recording via pw-record node kbrec, vis.cpp = T77), `keyboard-shim.so`, `grab/` (T73), `quoted-rx-test`, `scope-grab-shim.so`. Earlier: `/tmp/claude-1000/s/697557907097/scratchpad/{b,inst}` (gcc -Wall -Wextra; b built with master 0af7058 code, inst installed = PR #20 code), `bu`/`instu` (full UBSan build, master 0af7058 code), `tbg/` (Bit Grinder patches a-shift/b-zero/c-big .ams), `ubn/` (notes.mid, run1.sh), `nl/` (T70 old/new NoteList). Scratch can be cleared by a reboot; test scripts are in testdata/. Older: `/tmp/claude-1000/s/928287099077/scratchpad/inst` (master 745a9c3, before F32, for comparison), `instm` (b104f5b, before F31), `t65/`. Older scratch dirs are gone. Fake HW MIDI keyboard source: see `git show 9801524:docs/planning/Handover.md`.
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- JACK: no jackd in Claude's shell; ams restarts itself under pw-jack (S14a) and gets JACK from PipeWire (T65). If that fails, ams still loads/saves patches, timeout then gives rc 137 instead of 124.
- clang-tidy single file needs config.h: configure a build dir, add `-I<build>/src` (T63).
- Dialog tests without GUI clicks: LD_PRELOAD shim testdata/dialog-shim.cpp (T62, T64, T65) replaces QFileDialog/QMessageBox statics and invokes the slots via Q_COREAPP_STARTUP_FUNCTION + QTimer.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- Workflow rule (user, 2026-12-19): a branch is complete (code + all docs + Handover in post-merge form) BEFORE asking for push + PR. Then one push, one PR, one merge. No commits after the ask. CI run ids of a merged PR go into the docs of the next branch.
- Code style: `git clang-format master` on changed lines only; never format whole files (S22). Changing a member line right after a col-0 `public:`/`protected:` makes clang-format (AccessModifierOffset 0) reflow the rest of the class to col 0: indent that access label to 2 spaces instead. CI `format` checks the same with clang-format 21.1.8 (S23); a newer local clang-format may differ. New members in an old constructor init list make clang-format reflow the whole list: use in-class defaults (`bool x = true;`) instead.
- Shim tests: QAction shortcuts do not fire from QApplication::sendEvent key events; trigger the QAction instead. Methods called via invokeMethod must be slots or Q_INVOKABLE (PianoKeyboard::keyRect).
- Recording ams output headless: `pw-record -P '{ node.name = kbrec node.autoconnect = false }' --target 0 …`, then `pw-link ams_1:out_0 kbrec:input_FL` (+FR); `--target ams_1` records silence.
- Scope screenshot test (T73): run ams via `xvfb-run pw-jack env LD_PRELOAD=…` (ams' own pw-jack restart drops the shim), patch without LADSPA (missing-plugin box blocks loading).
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
3. `src/pianokeyboard.*`, `src/mainwindow.cpp` (createKeyboard, ShowKeyboard), `configure.ac` (Qt5 block), `src/scopescreen.*`, `src/modularsynth.cpp` (load, quotedRx), `src/notelist.cpp`, `src/m_vcpanning.cpp`, `src/m_bitgrind.cpp`, `src/midicontrollable.h`/`.cpp` (setValRT, MidiControllableFloat), `.clang-format`, `.github/workflows/format.yml`, `build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
