# Handover — AMS static analysis, beginner auto-connect, CI

Snapshot 2026-12-19, written for after merge of qt6/prep-deprecated (from master 7bf5145). Overwrite on each crosscheck.

## Current state
- master 7bf5145 = PR #1–#24 merged; qt6/prep-deprecated (Qt6 port step 1, S34, T72–T74) is the next PR. CI green, no releases, no artifacts > 14 days.
- Qt6 port step 1 done on qt6/prep-deprecated: Qt5 build with `-DQT_DISABLE_DEPRECATED_BEFORE=0x060000` (configure, Qt5 >= 5.4); setMargin → setContentsMargins (13), QRegExp → QRegularExpression (patch tag loader, ModularSynth::load), QMatrix → QTransform (canvas), QGLWidget → QOpenGLWidget (scopescreen, paintGL, black fill); Qt5OpenGL removed from configure and CI apt lists. prefwidget.cpp QPalette::Background left: only in dead `#if QT_VERSION < 4.4` branches.
- F37 open: user reports ams ends after some wrong mouse click (not reproducible). Tool: ./tmp/ams-gdb.sh (copy in testdata/ams-gdb.sh) <ams> [opts] [patch] runs ams under gdb (via pw-jack), keeps ./tmp/ams-crash-<time>.log on a crash. Review mouse handlers in step 2.
- Test helpers in docs/planning/testdata/: dialog-shim.cpp (T62, T64–T66), mkmidi.py + run1.sh (T69), notelist-test.cpp (T70), bitgrind-counter-sim.cpp (T71), quoted-rx-test.cpp (T72), scope-grab-shim.cpp (T73).
- User test build: ./tmp/testing/ (F31 code, old); not updated since.
- Remote branches: user deletes merged ones. User pushes and merges; Claude commits locally, gh read-only.

## Where work stopped
- No code work in progress after qt6/prep-deprecated merges.
- CI run ids of the qt6/prep-deprecated PR (format, build, master after merge) not yet recorded: put them in Tests.md T74 on the next branch (`gh run list -b qt6/prep-deprecated`).

## Next steps
1. Record qt6/prep-deprecated CI ids (T74) on the next branch.
2. Qt6 step 2 (Plan item 45): `--with-qt6` configure path (Qt6Core Qt6Gui Qt6Widgets Qt6OpenGLWidgets), Qt6 CI job, mouse/wheel event API, runtime check of old-style SIGNAL/SLOT strings, F37 review. Qt5 stays default. Install Qt6 dev packages first (user, system-wide: qt6-base-dev, qt6-tools-dev-tools?).
3. F37: crash log from the user (./tmp/ams-gdb.sh), then fix.
4. Manual tests (user): T73 scope GUI, T65 GUI (./tmp/testing), T50, T55, T57 GUI, T15, T18, T19, T22, T39, listen T30–T32, T36 (Tests.md).
5. Deferred, only on user request: .ts translations (new strings S24/S25/S27–S29), M3, M4, M12. Rest of M9/M11 = no effect.

## Open decisions (user)
- Make `format` a required check in branch protection? (GitHub setting)
- Start Qt6 step 2 now, or first manual GUI test of the scope (T73)?

## How to build / test
- Fresh build: `autoreconf -i`, then in a build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- CI: runs on push to master and on PRs. Check with `gh run list`, `gh run view <id> --log`; failed smoke runs print the ams log + gdb backtrace. Pin any new action to a full SHA (`gh api repos/<o>/<a>/releases/latest`, `.../commits/<tag>`).
- Local headless run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 4 5 <inst>/bin/ams -v [--no-autoconnect] [patch]`; rc 124 = OK (use `timeout -k 4`: JACK close can take > 2 s → 137). Links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` or `ams -A`.
- Scratch (this session): `/tmp/claude-1000/s/029524006158/scratchpad/{bd,inst}` (gcc, qt6/prep-deprecated code), `bc` (clang), `grab/` (T73 PNGs), `quoted-rx-test`, `scope-grab-shim.so`. Earlier: `/tmp/claude-1000/s/697557907097/scratchpad/{b,inst}` (gcc -Wall -Wextra; b built with master 0af7058 code, inst installed = PR #20 code), `bu`/`instu` (full UBSan build, master 0af7058 code), `tbg/` (Bit Grinder patches a-shift/b-zero/c-big .ams), `ubn/` (notes.mid, run1.sh), `nl/` (T70 old/new NoteList). Scratch can be cleared by a reboot; test scripts are in testdata/. Older: `/tmp/claude-1000/s/928287099077/scratchpad/inst` (master 745a9c3, before F32, for comparison), `instm` (b104f5b, before F31), `t65/`. Older scratch dirs are gone. Fake HW MIDI keyboard source: see `git show 9801524:docs/planning/Handover.md`.
- User-facing files go in repo `./tmp/` (excluded via .git/info/exclude): PR texts `tmp/pr/`, CI draft + logs `tmp/ci/`.
- JACK: no jackd in Claude's shell; ams restarts itself under pw-jack (S14a) and gets JACK from PipeWire (T65). If that fails, ams still loads/saves patches, timeout then gives rc 137 instead of 124.
- clang-tidy single file needs config.h: configure a build dir, add `-I<build>/src` (T63).
- Dialog tests without GUI clicks: LD_PRELOAD shim testdata/dialog-shim.cpp (T62, T64, T65) replaces QFileDialog/QMessageBox statics and invokes the slots via Q_COREAPP_STARTUP_FUNCTION + QTimer.
- Older tools (analyzer script, ASan build): `git show 9801524:docs/planning/Handover.md`.

## Gotchas
- Workflow rule (user, 2026-12-19): a branch is complete (code + all docs + Handover in post-merge form) BEFORE asking for push + PR. Then one push, one PR, one merge. No commits after the ask. CI run ids of a merged PR go into the docs of the next branch.
- Code style: `git clang-format master` on changed lines only; never format whole files (S22). Changing a member line right after a col-0 `public:`/`protected:` makes clang-format (AccessModifierOffset 0) reflow the rest of the class to col 0: indent that access label to 2 spaces instead.
- Scope screenshot test (T73): run ams via `xvfb-run pw-jack env LD_PRELOAD=…` (ams' own pw-jack restart drops the shim), patch without LADSPA (missing-plugin box blocks loading). CI `format` checks the same with clang-format 21.1.8 (S23); a newer local clang-format may differ.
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
3. `configure.ac` (Qt5 block), `src/scopescreen.*`, `src/modularsynth.cpp` (load, quotedRx), `src/notelist.cpp`, `src/m_vcpanning.cpp`, `src/m_bitgrind.cpp`, `src/midicontrollable.h`/`.cpp` (setValRT, MidiControllableFloat), `.clang-format`, `.github/workflows/format.yml`, `build.yml`, `sanitize.yml`; `src/m_vocoder.cpp` (allocFft/swapFft/rebuildFft)
