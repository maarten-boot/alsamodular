# Tests

Status column: PASS / FAIL / TODO (as of crosscheck #5 2026-12-17, HEAD a5ddc6b).

T1 (S1). Out-of-tree: `autoreconf -i`, `configure CXX=g++`, plain `make -j2` → exit 0, `src/ams` exists (since 21384e1 no B1/B2 workaround needed; see T23). PASS
T2 (S2). Same with `CXX=clang++ CC=clang` → exit 0. PASS
T3 (S3). Build logs in scratchpad (`b-gcc/build.log`, `b-clang/build.log`); counts in Findings.md. PASS
T4 (S4). `analyze-build --cdb compile_commands.json -o scan-report` completes; count in Findings.md (13). PASS Crosscheck #5 (fresh compile DB, no -ffast-math): 8 reports = FP1–FP3, M7 dead stores, ladspadialog nested dead store; F2/F3 reports gone; no new. PASS
T5 (S5). `run-clang-tidy-21 -p <build>` completes; count in Findings.md (134). PASS
T6 (S6). Findings.md lists every finding with location, rank, source, status. PASS
T7 (S7). Each fix commit = one category (a7bba16 uninit, e5ecfe9 UB placeholders, 9fdb07f patch input, 9bffbf3 memory errors found by ASan/UBSan). PASS
T8 (S8). Clean rebuild after fixes, warnings diffed vs baseline build.log (file+message, line numbers stripped, unique): crosscheck #4 gcc 14→11, clang 138→121; no new warnings (apparent "new" lines = two warnings interleaved by -j2; checked raw counts). PASS (crosscheck #4)
T15 (S11/F1). m_seq: combo shows "1" on new SEQ module (note_len = 0). TODO manual GUI check
T16 (S11/F2,F3). `clang++ --analyze` on midicombobox.cpp, midisliderbase.cpp, midicontrollable.cpp → no warnings. PASS

## Patch-file input (S10; F4, F5, F14–F21) — all PASS at 9fdb07f
Run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = still running after timeout = OK.
T9 (F4/F20). `testdata/case-c1.ams` (seq length 1000): old segfault (139); fixed → warning "sequencer length 1000 outside 1..32", rc 124.
T10 (F5). `testdata/case-c2.ams` (`Module 1`): old Qt ASSERT abort (134); fixed → "expected 5 fields", rc 124.
T11 (F17). `testdata/case-c3.ams` (`Program 999 1`): old abort (134); fixed → "program 999 outside 0..127", rc 124.
T12 (F15). `testdata/case-c4.ams` (#PARA# without #ARAP#): old hangs (killed 137); fixed → rc 124, GUI up.
T13 (F5–F21). `testdata/malformed-patch.ams`: every bad line gives a warning, no crash.
T14 (regression). `demos/JungleBird.ams` loads as before (stops at LADSPA-missing dialog when cmt plugin absent).

## Logic fixes (S11; F6–F8)
T17 (F6). intmidislider.cpp: no -Wself-assign in clang build; IntMidiSlider::componentType = ctor arg. PASS (build)
T18 (F7). textedit.cpp: no -Wimplicit-fallthrough in gcc build. Manual: middle-drag resize of text edit still works, event accepted. TODO manual GUI check
T19 (F8). Load colour file with distinct ColorModuleFont and ColorPortFont → both colours kept. Load old file without ColorPortFont → port font = module font. TODO manual GUI check (file dialog)
T20 (F9). synthdata.cpp: no -Waddress for jack_set_session_callback; headless run rc 124 (PipeWire returns -95 for session API, as before). PASS
T21 (F10). synthdata.cpp: pthread_mutex_init checked with `!= 0`; build OK, headless run rc 124. PASS
T22 (F11). New Scope module: Trigger tab shows "Continuous" (same as before fix); ScopeScreen ctor no longer writes M_scope refs; no -Wshadow-field-in-constructor-modified. Build PASS; GUI TODO manual check
T26 (F13). exp2_data int-index loop: standalone compare vs old loop, g++/clang++ -O2 → identical; g++ -O2 -ffast-math → old 3064 entries 1 ulp off, new matches exact reference. gcc+clang build OK, headless run rc 124. PASS

## Sanitizers (S11; F22–F28)
T27. ASan+UBSan clang build (`-O1 -g -fsanitize=address,undefined -fno-sanitize=vptr`), headless run of no-patch + 5 testdata + 101 demos, 8 s each. Result 2961de3: 24 runs with reports → F22 (19), F23 (3), F24 (1), F26 (1). Rerun at crosscheck #4 (78eb564): no sanitizer reports in 107 runs. PASS
T28 (F22). Quit with a patch loaded (SIGTERM → clean quit) under ASan → no use-after-free in module dtors. PASS 9bffbf3
T29 (F23). v8_seq_demo_1..3 under ASan → no heap-buffer-overflow in M_v8sequencer::generateCycle. PASS 9bffbf3
T30 (F24/F25/F27). vocoder_1 under ASan → no heap-buffer-overflow in M_vocoder::generateCycle. PASS 9bffbf3
T31 (F26). example_function under UBSan → no out-of-bounds index in M_function::generateCycle; Function module output follows drawn points. PASS f2dd773 (UBSan clean on example_function + malformed-patch; output values: manual listen/scope check TODO)
T32 (F28). v8_seq_demo_2, v8_seq_demo_3 under UBSan → no out-of-bounds auxMap index. PASS 9bffbf3
Note: under ASan most runs need SIGKILL after SIGTERM (slow teardown, pre-existing); normal gcc/clang builds quit on SIGTERM (rc 124).

## Build system (S1; B1, B2, B3)
T23 (B1). Fresh out-of-tree: `autoreconf -i`, `configure`, plain `make -j2` without manual `mkdir src/translations` → rc 0, `.qm` built. PASS Re-run crosscheck #5 after B3 (configure.ac changed): fresh gcc and clang dirs, configure + plain make -j2 rc 0, 2 .qm built, "extra compiler flags for x86_64... none". PASS
T24 (B2). After `touch src/textedit.cpp`, plain `make -j2` → rc 0, no lupdate run, tracked `.ts` unchanged. PASS
T25 (B2). `make -C src update-translations` (out-of-tree) → rc 0, lupdate updates srcdir `.ts`. PASS (changes reverted)
T33 (B3). After `autoreconf -i`, configure on x86_64 prints "extra compiler flags for x86_64... none"; no `-ffast-math`/`-march` in compile lines; clean gcc/clang rebuild, warnings unchanged vs crosscheck #4. PASS 174e849
T34 (B3). `case $host_cpu`: i?86 → `-msse -mfpmath=sse`, x86_64/aarch64/armv7l → none (shell check). PASS
T35 (B3). FTZ/DAZ: standalone test, MXCSR 0x1f80 → 0x9fc0 in the calling thread only; FLT_MIN*0.5 = 5.9e-39 before, 0 after. Full ASan/UBSan run (107 patches) without -ffast-math: no reports. PASS 174e849
T36 (B3). Denormal CPU load on reverb tails (GVerb etc.) not measurable here: LADSPA plugins missing. TODO (user, with plugins installed)

## Cleanup (S9, S11; B5, M1, M2, M5, M6, M7)
T37 (B5/M2/M5/M6). gcc + clang rebuild after c368de6: warnings removed (ccomplex, deprecated-copy MidiControllerKey, unused CF_HIDERECENTFILES/textRect, 6 unused params), none new vs HEAD before change. PASS c368de6
T38 (M7). clang analyzer on modularsynth, m_vocoder, midiwidget, ladspadialog, mainwindow: 0 warnings. PASS c368de6
T39 (M1/M7). Headless gcc + clang: analog_memory_1 (Comment/#PARA#), vocoder_1, v8_seq_demo_2 rc 124. PASS c368de6. Manual: Ctrl+N/O/D/I/S/Q/B/H shortcuts work in GUI. TODO manual GUI check

## Manual checks on Ubuntu 24.04 (user; T15, T18, T19, T22, T26/T31, T27–T32 listen, T36, T39)
Setup (PipeWire; JACK via `pw-jack`):
```bash
sudo apt install build-essential autoconf automake libtool pkg-config \
  qtbase5-dev qttools5-dev-tools libqt5opengl5-dev \
  libasound2-dev libjack-jackd2-dev pipewire-jack \
  libfftw3-dev libzita-alsa-pcmi-dev ladspa-sdk \
  swh-plugins cmt tap-plugins qpwgraph
git clone https://github.com/maarten-boot/alsamodular.git
cd alsamodular && git checkout analysis/static-check
autoreconf -i
mkdir ../ams-build && cd ../ams-build
../alsamodular/configure CXXFLAGS="-O1 -g -Wall -Wextra"
make -j2
HOME=$(mktemp -d) pw-jack ./src/ams -J    # temp HOME keeps real config untouched
# branch feature/autoconnect: plain `./src/ams` also works (re-exec under pw-jack, auto-connect).
# Starter patch is read from the installed demos dir: configure --prefix=$HOME/ams-test, make install,
# then run $HOME/ams-test/bin/ams
```
swh-plugins, cmt, tap-plugins = LADSPA plugins (needed by demos and T36).

GUI:
- T15: Module → Sequencers → SEQ 24 (or SEQ 32), open config → note-length combo shows "1".
- T18: add Comment module, middle-drag its text box → box resizes, no glitch.
- T19a: File → Load Colors…, `colors/colordef01.acs` (no ColorPortFont) → port font = module font (yellow).
- T19b: copy colordef01.acs, add line `ColorPortFont 0 255 255`, load → module font yellow, port font cyan.
- T22: add Scope module, open config, Trigger tab → "Continuous".
- T39: Ctrl+N New, Ctrl+O Open, Ctrl+D Open demo, Ctrl+I Open demo instrument, Ctrl+S Save, Ctrl+Q Quit,
  Ctrl+B Start synthesis, Ctrl+H Stop synthesis → each works.

Listen (File → Open demo; connect outputs to speakers in qpwgraph):
- T30 listen: vocoder_1 → clean vocoder sound, no clicks or dropouts (F25, F27).
- T32 listen: v8_seq_demo_2, v8_seq_demo_3 → aux outputs carry sound (F28).
- T31 listen: example_function → output follows drawn function (F26).

CPU:
- T36: patch with GVerb (swh), let reverb tail decay to silence, watch `ams` in `top` → no CPU rise during tail (B3 FTZ/DAZ).

Results: report PASS/FAIL per test id; update the matching T line above.

## Beginner auto-connect (S12–S16; branch feature/autoconnect)
Automated on this host (Ubuntu 26.04, PipeWire 1.6, pipewire-jack, no pipewire-alsa), gcc build installed to a scratch prefix,
`HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 N <ams>`. Fake MIDI keyboard = small ALSA seq client, port type HARDWARE.
T40 (S12). `pw-jack ams`: log "JACK: 2 output(s) connected to playback"; pw-link: ams_1:out_0 → playback_FL, out_1 → playback_FR; inputs unconnected. PASS
T41 (S13). Fake keyboard running before start → "MIDI: connected FakeKbd MIDI 1"; aconnect: FakeKbd → ams in. PASS
T42 (S13). Fake keyboard started while ams runs (hot-plug) → connected within ~1 s; no "Unsupported MIDI event" lines. PASS
T43 (S16). `--no-autoconnect`: no JACK links, no MIDI subscriptions. PASS
T44 (S14a). Plain `ams` (no pw-jack typed, no JACK server): "No JACK server; starting again under pw-jack", then T40 result. PASS
T45 (S14c). `AMS_PWJACK=1 ams` (no re-exec) and `ams -A`: "ALSA playback device "pulse" opened with 2 outputs (desktop sound, no capture)"; PipeWire shows one Stream/Output/Audio node, no capture node; "pipewire" pcm not defined here → skipped without alsa-lib error. PASS
T46 (S14c). Read/write backend renders audio: test ALSA config maps pcm "pipewire" to a file plugin; starter patch + fake keyboard notes → non-zero samples (peak 0.999). PASS
T47 (S15). No patch argument → starter patch loaded (Module::portmemAllocated 212992 vs none without); window title "noname"; demos given on the command line load instead (vocoder_1, v8_seq_demo_2, analog_memory_1, example_function rc 124). PASS
T48 (S16). Prefs file gets "AutoConnect 1" / "StarterPatch 1" by default; with both 0 in the prefs file: no connections, no starter patch, values kept on quit. PASS
T49 (S1, S8). Clean gcc and clang builds (-O1 -g -Wall -Wextra) rc 0; warnings vs crosscheck #6: none new (gcc only the 3 JACK session ones); clang analyzer on changed files: only the old main.cpp `top` leak report (Qt deletes on close). PASS
T50 (S12–S16, manual, user, Ubuntu 24.04):
- Plug in a USB MIDI keyboard, start `ams` from the menu or a terminal, no options → keys play sound at once.
- Without a USB keyboard: VMPK (`sudo apt install vmpk`) is a software source → not auto-connected (by design, S13). Connect once: VMPK Edit → MIDI Connections → MIDI OUT driver ALSA (not its built-in synth), output `ams_1 Midi:ams in` (or `aconnect`, or qpwgraph). Or use the built-in keyboard (S35, T79). Hot-plug/replug steps need a real USB keyboard.
- Unplug and replug the keyboard while ams runs → plays again.
- Preferences → Misc: untick "Auto-connect audio and MIDI", restart → no sound until connected by hand (qpwgraph); tick again → connects at once.
- Untick "Load starter patch at start", restart → empty patch.
- Without package pipewire-jack (`sudo apt remove pipewire-jack` only if you want to test this) → ams still plays (ALSA desktop backend, slightly more latency).
TODO manual

## CI (branch ci/github-actions)
T51 (S1, S2, S10). GitHub Actions `build` on ubuntu-24.04: gcc and clang jobs build + install rc 0; smoke test under `jackd -d dummy`, offscreen Qt: starter patch, --no-autoconnect, all docs/planning/testdata patches, demos example_basic_vcf, vocoder_1, v8_seq_demo_2, analog_memory_1, example_function → each rc 124. PASS run 50299199518 (d8da272), 12/12 gcc + clang
T52 (F29). CI smoke test demos/vocoder_1 under jackd dummy: rc 124 for gcc and clang (was rc 139, backtrace m_vocoder.cpp:281). Local: vocoder_1 with PIPEWIRE_QUANTUM 256/44100 and 1024/44100 rc 124. Guard cyclesize > fftsize/2 (silence) checked by index analysis only (raising the quantum at run time would change the user's desktop audio). PASS CI run 50299199518

## Follow-ups (branch fix/followups)
T53 (S17). Local, pw-jack, vocoder_1.ams --no-autoconnect, PipeWire clock.force-quantum 4096 → 256 → 0 (back to 1024) while running: stderr "vocoder: FFT size now 16384", "1024", "4096"; rc 124, no crash. PASS gcc; same under local ASan+UBSan build: no reports, --nogui rc 124. clang build: no new warnings
T54 (S18, F30). `ams --nogui` and `ams -g` (--no-autoconnect, offscreen): rc 124 (was: --nogui SIGSEGV rc 139; -g ignored SIGTERM, rc 137); log ends "Closing synthesizer..." "Closing JACK...". PASS
T55 (S19, manual GUI). Start `ams` without a patch: title "ams_1 - (1) - [example_basic_vcf.ams (starter, unsaved)]" (synth name and poly as configured); File → New → "[noname]"; Save As → file name. TODO manual
T56 (S20). sanitize run (PR #6 via pull_request trigger, or Actions → Run workflow): job green; log shows rc=124 for each run and "vocoder: FFT size now" lines. Run 50377490064 (master, manual) FAIL at apt (no jack-example-tools on 24.04; jack_bufsize is in jackd2). PASS run 50377967820 (PR #6, 8960d5d): 13 smoke runs rc 124 incl. --nogui, no sanitizer reports; jack_bufsize 4096/256/1024 → "FFT size now 16384/1024/4096", rc 124. build 50377967786 green
T57 (S21). Build gcc -Wall -Wextra: no new warnings in m_vocoder.cpp. Headless vocoder_1 (--no-autoconnect, pw-jack, cycle 1024): rc 124 (2 runs). PASS 2026-12-18. CI PR #8: build 50382527032 green, sanitize 50382527061 green (13 smoke rc 124, FFT rebuild 16384/1024/4096, no sanitizer reports). Manual GUI: vocoder Configure → Bins/Channel max shows 999 also when ams started at quantum 256; drag to 999, audio stays, no crash. TODO manual
T58 (S22). Append a badly formatted function to a src file; `git clang-format --diff` changes only those lines (2-space, own-line function brace, `int *a`). PASS 2026-12-18 (clang-format 21.1.8). Whole-tree run would change ~13,700 of 26,300 lines → no full reformat.
T59 (S23, local). Check step extracted from format.yml, run in a scratch clone with the pinned wheel (hash verified): good new function → rc 0 "Changed lines OK"; badly formatted new function → rc 1 + diff + error; README only → rc 0; reformat-worthy edit of an old line → rc 1; merge commit of good branch → rc 0; unknown base → rc 2 error. PASS 2026-12-18.
T60 (S23, CI). PR for ci/format-check: format job green (only .clang-format-clean lines changed). PASS 2026-12-18 PR #10: format 50391325608 (clang-format 21.1.8, "no modified files to format", "Changed lines OK"), build 50391325497 green.
T61 (S24/M8). Headless, HOME=tmp, --no-autoconnect. Bad values → rc 1, one "ams: invalid value" line, no JACK/GUI start: `-y 200`, `-y 0`, `-y abc`, `-y 4x`, `-y ''`, `-p 0`, `-p 99999`, `-n 0`, `-r 100`, `-i -2`, `-o 99`, `-e 11`, `-e nan`, `-y 99999999999999999999`. Good values start normally (timeout rc 124): `-y 128`, `-y 8 -e 2.5`, `-p 1024 -n 2 -r 48000 -i 2 -o 2`. `--help` shows "-y, --poly <1..128>". Before the fix (master main.cpp): `-y 200` → crash; `-y abc` → poly 0 starts silently. PASS 2026-12-18 (gcc -Wall -Wextra, only the 3 known JACK session warnings; main.cpp clang -Wall -Wextra clean): all 14 bad cases rc 1 with message, 3 good cases rc 124, help aligned. Master main.cpp relinked: `-y 200` rc 139 (SIGSEGV), `-y abc` rc 124. CI PR #12: format 50400129216 green, build 50400129185 green.
T62 (S25/M9). Headless, HOME=tmp, --no-autoconnect, LD_PRELOAD shim `testdata/dialog-shim.cpp` (build: `g++ -shared -fPIC -o shim.so dialog-shim.cpp $(pkg-config --cflags --libs Qt5Widgets)`; env T_LOAD/T_SAVE replace the file dialogs, message boxes print `T_BOX`, calls loadColors then saveColors, exits). Check saved output: defaults save; good file load+save = same; default round trip = same; old file without ColorPortFont → port font = module font; 5000-char word + ColorCable → cable loaded, no crash; empty file → unchanged, no warning. Bad: truncated, 300, -1, `abc` → warning, colors unchanged. Save to symlink → /dev/full → write warning; read-only dir → "Could not save file."; missing file → "Could not open file.". PASS 2026-12-19 (gcc -Wall -Wextra, no new warnings): all 13 cases. Master modularsynth.cpp relinked: truncated → ColorBackground 1 2 3 + ColorJack 0 0 0 (partial, no warning); 300 / abc → 0 0 0, no warning; /dev/full → no warning. CI PR #14: format 50473390618 green, build 50473390638 green. Master after merge: build 50474203774. Docs PR #15: build 50474622539 green, master 50475380908 green.
T63 (S26/M10). clang-tidy `-checks=-*,bugprone-integer-division` on m_vcdelay.cpp (flags: Qt5Widgets cflags, -Isrc, -I<build>/src for config.h): master 1 warning (line 84), fix none, no compiler errors. Equality check: old and new delay_frames formulas over 1,000,001 delay values 0..10 → 0 mismatches. Build -Wall -Wextra: no m_vcdelay warnings. Headless demos/vcdelay_1.ams --no-autoconnect: rc 124. PASS 2026-12-19. CI PR #16: format 50477089889 green, build 50477089958 green; master after merge 50477519042 green.
T64 (S27/M11). Headless, HOME=tmp, --no-autoconnect, shim `testdata/dialog-shim.cpp` with T_ACTION=saveas (MainWindow::fileSaveAs → T_SAVE). Patch = demos/bass.ams with `ComboBox 5 0 99 1`, `ComboBox 14 0 -1 1`, plus `Tab "t"`, `Frame "f" 0`, `Parameter "wave15" 15 7` (VCO controllable 7 = Aux Wave Form), `Program 0 99`. Expect in saved patch: ComboBox 5 → 2, 14 → 0, 15 (preset) → 2; two "Patch: ComboBox value … out of range 0..2" warnings. Unchanged bass.ams: combo values 0 kept. PASS 2026-12-19 (gcc -Wall -Wextra, 0 warnings in the 30 rebuilt files). Master binary: saved 99, -1, 99, no warning. ("Parameter list too short" for the non-float parameter is old, both binaries.) Note: JACK was not running in the test shell, no audio processed. CI PR #17: format 50479977105 green, build 50479977144 green. Master after merge: build 50480384020 green.
T65 (S28/F31). Headless, HOME=tmp, --no-autoconnect, JACK via pw-jack. Patch = demos/analog_memory_1.ams with `ISlider 1 0 25` (N, range 1..20), `ISlider 6 0 0`, plus Seq (`Module 12 20 … 8 0`, `ISlider 20 1 0` = bpm, range 3..300) and VCO (`Module 1 21 …`, `ISlider 21 2 0` = subharmonic, range 1..16). Expect: 4 warnings "Patch: ISlider value … out of range", saved patch (shim T_ACTION=saveas) has 20, 1, 3, 1; plain run rc 124. PASS 2026-12-19 (gcc -Wall -Wextra, no new warnings). Master binary: rc 139 (3 of 3 runs), gdb: SIGSEGV m_analogmemory.cpp:138 `buf[l1][i] = …` (cells 2^25 > 2^20 buffer). Patch without the N=25 line: master no crash in 20 s (bpm 0 / subharmonic 0 not reached or no signal headless), new binary 3 warnings. LSlider: same code path (MidiControllable<float>), not run (needs LADSPA plugin with int port). Test build for the user: ./tmp/testing/ (ams + slider-range-test.ams + README). CI PR #18: format 50481750755 green, build 50481750783 green. Master after merge: build 50482139380 green. Crosscheck PR #19 (docs/crosscheck-f31): build 50482733309 green; master after merge: build 50484325078 green.
T66 (S29/F32). Headless, HOME=tmp, --no-autoconnect, JACK via pw-jack, shim T_ACTION=saveas. Patch = demos/analog_memory_1.ams with a Delay module between module 6 and the output (`Module 4 30 …`, `ColorP 0 0 30 6 …`, PCM out input 1 from 30), `FSlider 30 0 1638400000 0 -1638400 3276800 1` (delay 100000, range 0..10, user min/max -100..200), LFO `FSlider 4 0 2000000 1 …` (log, exp = inf, range 0..100), LFO `FSlider 5 0 -2000000 1 -2000000 2000000` (log, exp = 0, in range). Expect: 2 warnings (delay 100000 → 10, LFO inf → 100), none for module 5; saved patch has `FSlider 30 0 163840 0 0 163840`, `FSlider 4 0 75451 1 -150902 75451`, `FSlider 5 0 -150902 1 -150902 75451`. PASS 2026-12-19 (gcc -Wall -Wextra, no new warnings). Master binary (745a9c3): delay 100000 → rc 139 (2 of 2 runs); delay 100 → rc 124 (read before buf lands in mapped heap). All 101 demos load (timeout -k 4 4: 23 rc 124, 78 rc 137 = slow JACK close, no crash); FSlider warnings only in example_vco_add (5), sequence01, sequence01b, sequence02 (1 each): VCO PW 0, range 0.1..0.9, PW gain 0 → same sound. CI PR #20: format 50488695399 green, build 50488695445 green (gcc, clang). Master after merge: build 50497427780 green.
T67 (S30/F33). UBSan build (`-fsanitize=undefined,float-divide-by-zero,float-cast-overflow`), headless, HOME=tmp, --no-autoconnect, JACK via pw-jack. Patches: CVS → Bit Grinder (In and Bits VC) → PCM out. a: bits 24, mod 1, CV 5 (29 bits); b: bits 1, mod −1, CV 1 (0 bits); c: bits 24, mod 0, input CVS 5 V × Amp 10 × Amp 10 = 500 V. Master code: a shift exponent −3 (lines 103/104), b division by zero (106), c float→int overflow 8.4e9 (100); a and b also float→int overflow 5.6e19 / 1.0e21 = uninitialized sval. Fix: 0 runtime errors, rc 124 for all three. Equivalence: standalone old vs new formula, bits 1..26 step 0.37, input −63.99..63.99 step 0.0013: 6986542 cases, 0 differ. gcc -Wall -Wextra build: no new warnings. PASS 2026-12-19. CI PR #21: format 50499293430 green, build 50499293434 green (gcc, clang). Master after merge: build 50499688418 green.
T68 (S31/F34, UBSan sweep). Full UBSan build of master 0e2f45f (`-O1 -g -fsanitize=undefined,float-divide-by-zero,float-cast-overflow`), all 101 demos headless, HOME=tmp, --no-autoconnect, JACK via pw-jack, `timeout -k 4 6`: 23 rc 124, 78 rc 137 (slow JACK close), no crash. Only finding: m_vcpanning.cpp:37 division by zero (constructor, poly 1) in example_vc_panning, example_vc_panning_lfo, example_vcdoubledecay. Fix: 0 runtime errors in those 3 demos; example_vc_panning at -y 2, 3, 8: 0 errors. gcc -Wall -Wextra: no new warnings. Limit: no MIDI notes played and 6 s per demo, so note-triggered paths (envelopes, MCV, sequencer gates driving voices) are only partly covered. PASS 2026-12-19. CI PR #22: format 50508761166 green, build 50508761229 green. Master after merge: build 50511270388 green.
T69 (S33/F36, UBSan sweep with notes). Same UBSan build as T68 (test/ubsan-demos code). Each demo: ams headless, --no-autoconnect; driver `run1.sh` waits for ALSA client "ams_N Midi", plays notes.mid (generated by mkmidi.py: notes 0..127, velocity 1/64/100/127, 10-note chord + retrigger, sustain on/off, pitch bend sweep, CC 1/7/10/74 sweeps, velocity-0 note off, channels 1/2/10, program change 0/1/2/127, 30 fast notes, all notes off; ~4.2 s) with aplaymidi, then SIGTERM. Note reception checked with gdb dprintf under pw-jack: 65 note on, 63 note off. All 101 demos at poly 1 and -y 8: aplaymidi rc 0 in every run, no crash (poly 1: 23 rc 124, 78 rc 137; poly 8: 24/77). Only finding: notelist.cpp:57 index -1 (23 demos, poly 1 only). Fix: these 23 demos + bitgrinder_1 at -y 8: 0 runtime errors. PASS 2026-12-19. Scripts: testdata/mkmidi.py, testdata/run1.sh (needs notes.mid next to run1.sh). CI PR #23: format 50511917127 green, build 50511917137 green. Master after merge: build 50512589512 green. Crosscheck PR #24 (docs/crosscheck-f36): build 50513388753 green; master after merge: build 50513406097 green.
T70 (S33/F36). Unit test testdata/notelist-test.cpp, ASan+UBSan: NoteList vs std::list reference, 2000 runs × 200 random push/delete (notes 60..71 + 128), check lastNote/anyNotesPressed after each step and reset at the end; plus pushNote(200)/(-3). New: 400000 ops, 0 mismatches, out-of-range ignored. Old (master): index -1 at lines 43 and 57, invalid bool load (notesPressed overwritten), then endless loop (timeout). PASS 2026-12-19.
T71 (S32/F35). Simulation testdata/bitgrind-counter-sim.cpp of Part 1 (old vs new), rate 48000: poly 1, factor ≤ 1, 50 × 48000 frames with random CV: 0 differing frames. Poly 2, rate 0.25, 480000 frames: old voice 0/1 = 239999/0 samples, new 119999/119999. Rate 6 for 1 s then 0.1: samples in 2nd second old 48000, new 4800. UBSan: T67 patches at -y 4: 0 errors. gcc -Wall -Wextra: no new warnings. PASS 2026-12-19.

## Qt6 port, step 1 (branch qt6/prep-deprecated)
T72 (S34, QRegExp). testdata/quoted-rx-test.cpp (Qt5Core, has both classes): every Tab/Frame/Parameter/PresetName line of demos, instruments, tutorial and testdata patches, plus edge cases (no quotes, empty quotes, unterminated quote) parsed with old QRegExp code and new QRegularExpression code; name and rest after the closing quote compared. PASS 2026-12-19: 905 lines, 0 diffs.
T73 (S34, scope). testdata/scope-grab-shim.cpp (LD_PRELOAD; opens every ScopeScreen window and saves a PNG after T_DELAY ms), `xvfb-run pw-jack env LD_PRELOAD=… ams --no-autoconnect demos/bitgrinder_1.ams` (patch without LADSPA: a missing-plugin message box blocks the load). Old binary (QGLWidget) vs new (QOpenGLWidget): both show the trace, axes and "36 ms" text on black. PASS 2026-12-19 (first try had a dark green background from the palette; fixed to black as before). Manual GUI (user): open a Scope module in a real session, check trace runs smoothly, resize, trigger modes; CPU load similar. TODO manual
T74 (S34, build). Fresh autoreconf + configure: "Qt5Core Qt5Gui Qt5Widgets >= 5.4... yes", QT_CXXFLAGS has QT_DISABLE_DEPRECATED_BEFORE=0x060000. gcc and clang -Wall -Wextra: rc 0, only the 3 known JACK session warnings. `ldd ams`: no libQt5OpenGL. Headless (offscreen, --no-autoconnect) example_ams_demo_scope_spectrum, bitgrinder_1, instruments/miniams, bass_presets: same rc and same warning count as the old binary. `git clang-format --diff master`: clean. PASS 2026-12-19. CI: TODO (PR).

## Built-in keyboard (branch feature/builtin-keyboard)
T75 (S35b–f, events). testdata/keyboard-shim.cpp (LD_PRELOAD; synthetic mouse/key events after T_DELAY ms), `xvfb-run pw-jack env LD_PRELOAD=… ams -v --no-autoconnect demos/example_basic_vcf.ams`, `aseqdump -p <ams_1 Keyboard>` during the run. Expect: `aconnect -l` shows "ams_1 Keyboard:keyboard" Connecting To "ams_1 Midi:ams in"; events on channel 0, velocity 100: mouse C4 → on/off 60; drag C4→E4→G4 → 60, 64, 67 each on then off; keys Z+Q → on 48, 60, off 48, 60; Page Up then Z → on/off 60; hold X then View → Keyboard off → on/off 62 (released on hide); action shortcut Ctrl+K, hide → not visible + unchecked, show → visible. PASS 2026-12-21: 8 note on, 8 note off, exactly as expected.
T76 (S35b, sound). Same run with pw-record (node kbrec, linked by hand to ams_1:out_0/1; ams --no-autoconnect, so nothing reaches the speakers), RMS per 0.25 s: 0 for the first ~4 s (no notes), 15000 while the shim plays, back to 0 after the note offs (envelope release). PASS 2026-12-21.
T77 (S35a, preferences / --nogui). ams_1.cfg gets `ShowKeyboard 1` after a normal run; set to 0 → next start dock hidden, View → Keyboard unchecked, value stays 0 after quitting. `ams --nogui`: only "ams_1 Midi" client, no "ams_1 Keyboard". PASS 2026-12-21.
T78 (S35g, build). gcc and clang -Wall -Wextra: no new warnings. `git clang-format --diff master`: clean. Contrast (WCAG): white/black keys and labels 21:1, pressed white key #1F4E9C vs white label 8.0:1, pressed black key #8AB4F8 vs black 10.0:1, focus frame vs white 8.0:1. Screenshot (Xvfb): dock under the patch canvas, controls row (Octave C3, Velocity 100, Channel 1, All notes off), 4 octaves C3..B6 at 750 px, C3/C4 drawn pressed while held. PASS 2026-12-21. CI smoke runs on a runner without /dev/snd/seq → keyboard disabled path. CI: TODO (PR).
T79 (S35, manual GUI, user). Start ams (any patch, e.g. example_basic_vcf): keyboard at the bottom. Click keys → sound; drag across → glissando; click the keyboard once (blue frame), play Z S X … and Q 2 W …; Page Up/Down; change Velocity (louder/softer if the patch uses velocity) and Channel (no hanging note); All notes off; close the dock with its X → View → Keyboard unticked, Ctrl+K brings it back; restart → same state. VMPK still works next to it. TODO manual

