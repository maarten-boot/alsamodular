# Findings — static analysis 2026-12-16

Tools: g++ 15 (`-Wall -Wextra`), clang++ 21 (`-Wall -Wextra -Wshadow -Wconversion -Wnull-dereference ...`),
clang static analyzer (analyze-build), clang-tidy 21 (bugprone, clang-analyzer, cert, performance).
Raw counts (baseline): gcc 18 unique warnings, clang 515 unique (mostly float/int conversion), analyzer 13, clang-tidy 134.
After fixes (clean clang rebuild, 9fdb07f): 499 unique warnings, no new ones — only the midicontrollable.h null-dereference warnings are gone.
Crosscheck #2 (clean rebuilds, 21384e1): clang 511→489, gcc 17→13 unique (with line numbers); no new warnings. Gone: self-assign, null-dereference, shadow-field-in-ctor-modified, pointer-bool/-Waddress, implicit-fallthrough.

Rank: **C** = crash/UB, **L** = logic bug, **B** = build system, **M** = minor/cleanup, **FP** = false positive.
Status: open / fixed (commit) / wontfix. Line numbers refer to baseline 3ad732a (master); modularsynth.cpp lines shifted by 9fdb07f.

## Confirmed bugs

| ID | Rank | Location | Description | Source | Status |
|----|------|----------|-------------|--------|--------|
| F1 | L/UB | src/m_seq.cpp:66 | `note_len` read uninitialized: combo `setCurrentIndex(garbage)` shows empty, gate length `4 - note_len` random | review (analyzer area) | fixed a7bba16 |
| F2 | C | src/midicontrollable.h:37-39 | `getValue/getMin/getMax` return `*(int*)0` — UB, clang may delete instead of trap | clang, analyzer | fixed e5ecfe9 |
| F3 | C | src/midicontrollable.h:52-54 | `minString/maxString/valString` return `*(QString*)NULL` — null reference UB | clang, analyzer | fixed e5ecfe9 |
| F4 | C | src/modularsynth.cpp:1725 | seq length `subID1` from patch file not bounds-checked; >32 overflows `pitchTab[4]` (stack) and `pitch/gate/velocity[32]` in M_seq | review | fixed 9fdb07f (verified T9) |
| F5 | C | src/modularsynth.cpp (77×) | `tokens[N]` on patch-file lines with almost no `count()` check; malformed/truncated patch → out-of-range crash | review | fixed 9fdb07f (verified T10, T13) |
| F6 | L | src/intmidislider.cpp:7 | `componentType = componentType;` self-assign; member `componentType` never set | clang -Wself-assign | fixed 078e435 |
| F7 | L | src/textedit.cpp:56,72 | missing `break` after `ev->accept()`; falls into `default: ev->ignore()` | gcc -Wimplicit-fallthrough | fixed 078e435 |
| F8 | L | src/modularsynth.cpp:1534 | color file load: `ColorPortFont` stored into `colorModuleFont`; then `colorPortFont = colorModuleFont` → module font overwritten by port font | clang-tidy branch-clone | fixed 078e435 |
| F9 | L | src/synthdata.cpp:572 | `if (jack_set_session_callback)` always true (no weak symbol) — dead check; JACK session API deprecated | gcc -Waddress, clang | fixed 6ef3b5f |
| F10 | L | src/synthdata.cpp:60 | `pthread_mutex_init(...) < 0` never true (returns errno > 0); init failure not detected | clang-tidy posix-return | fixed 6ef3b5f |
| F11 | L | src/scopescreen.cpp:32-39 | ctor body assigns via reference params (same objects as ref fields) → resets M_scope values; overrides M_scope `triggerMode = 1` with CONTINUOUS (0). User: keep continuous → default set once in M_scope, ctor no longer writes refs. | clang -Wshadow-field-in-constructor-modified | fixed b6245ef |
| F12 | L | src/m_quantizer.cpp:215 | `qsig[l1] / 12` integer division in float expr — check intent. Input offset +100 V → qsig ≥ 0 for input > −100 V, so integer `/ 12` is a true octave floor (same as line 178). Intended. | clang-tidy | closed, no change (user 2026-12-16) |
| F13 | L | src/synthdata.cpp:104 | float loop counter `f += 1.0/EXP2_BUF_LEN`; rounding may give wrong iteration count → `exit(-1)` guarded. Count was exact (step 2^-15), but under -ffast-math values 1 ulp off. Rewritten with unsigned index, guard removed. | clang-tidy cert-flp30 | fixed c826b0f |
| F14 | C | src/modularsynth.cpp FSlider | optional midisign: `count() > 6` then reads `tokens[7]` → one past end on 7-field lines | review (F5 work) | fixed 9fdb07f |
| F15 | C | src/modularsynth.cpp `#PARA#` | comment without closing `#ARAP#` → `readLine()` at EOF forever: infinite loop, app hangs | review, verified hang | fixed 9fdb07f |
| F16 | L | src/modularsynth.cpp MIDI tags | `qs.contains("MIDI")` matched any line, e.g. `Parameter "MIDI Vol" ...` parsed as MIDI controller | review | fixed 9fdb07f |
| F17 | C | src/modularsynth.cpp Program | program index from file indexes `presetList[MAX_PRESETS]` unchecked (999 / -1 → abort) | review, verified abort | fixed 9fdb07f |
| F18 | C | src/modularsynth.cpp Frame | frame tab number → `GuiWidget::setTab` → `tabList.at()` unchecked | review | fixed 9fdb07f |
| F19 | C | src/modularsynth.cpp Function/Point | point count (array dim, divisor `pointCount-1`) and function/point indices unchecked | review | fixed 9fdb07f |
| F20 | C | src/modularsynth.cpp Module | ad/mix/stereomix/function/vcorgan/dynamicwaves counts from file overflow fixed arrays (same as F4) | review | fixed 9fdb07f |
| F21 | C | src/modularsynth.cpp Parameter | `tokens.isEmpty()` never true after split; `tokens[1]` read with 1 field | review | fixed 9fdb07f |
| F22 | H | src/modularsynth.cpp:154 ~ModularSynth | quit: SynthData is QObject child created before modules → deleted first by deleteChildren; module dtors (Module, M_pcmout, M_vcdelay, M_analogmemory) then read freed `synthdata` → heap-use-after-free | ASan (19/107 patches at quit). Note: ~MainWindow calls clearConfig first (deleteLater never runs) → fix deletes all Module children | fixed 9bffbf3 |
| F23 | M | src/m_v8sequencer.cpp:471 | `m_step[1l][l2]` typo (`1l` = long 1) for `m_step[l1][l2]`: gate out uses voice 1 for all voices; poly=1 → heap-buffer-overflow read in JACK thread | ASan (v8_seq_demo_1..3) | fixed 9bffbf3 |
| F24 | M | src/m_vocoder.cpp:338,364,375 | `[fftsize - l2]` with l2=0 / `[fftsize - lclfrq]` with lclfrq=0 → read/write one past end of FFT buffer (RT thread) | ASan (vocoder_1) | fixed 9bffbf3 |
| F25 | M | src/m_vocoder.cpp:178-182,305,346 | FFT buffers are std::vector with `reserve()` not `resize()` → size 0, every `operator[]` is UB; `modinbackward = modoutforward` copies empty vectors = no-op (comment says copy intended) | review (from F24). With resize the copies around the frequency shift are real → vocoder freq shift now reaches the pitch-shift stage (sound change) | fixed 9bffbf3 |
| F26 | M | src/function.cpp:87 / m_function.cpp:108 | `Function::updateFunction()` body fully commented out → `f` (float_function) never filled; M_function::generateCycle uses uninitialised `f`, index `i` walks below 0 → Function module output undefined. Fix: updateTable() fills f from point (output = −y, Linear mode = identity), called on load/drag/pointCount; index kept between sentinels | UBSan (example_function) | fixed f2dd773 |
| F27 | M | src/m_vocoder.cpp ~490-515 | channel map: `localchannels` = negative float → unsigned (UB), `i = l2 - channels` negative float → unsigned (UB), head index `l2 + channels` past fftsize. Fixed: clamp in float, integer window width (fractional Bins/Channel now truncated), indices bounded | ASan+UBSan (vocoder_1, after F24 fix) | fixed 9bffbf3 |
| F28 | M | src/m_v8sequencer.cpp ~433 | aux outputs index `auxMap[..][state - myfirststate]` without range check → index −8 in chained sequencers. User: hold last aux values when state is not ours | UBSan (v8_seq_demo_2,3) | fixed 9bffbf3 |
| F29 | M | src/m_vocoder.cpp:114,281 / synthdata.cpp initJack | JACK: `cyclesize` = 0 until the first process callback; a patch loaded before it builds the vocoder with `fftsize = 0` → `fftsize - cyclesize` (unsigned) wraps → slide loop writes far past `modbuf` → SIGSEGV in JACK thread. Also any later buffer growth (PipeWire changes quantum at run time) with `cyclesize > fftsize/2` indexes past `modoutbackward`. Fix: initJack sets cyclesize from `jack_get_buffer_size`; vocoder falls back to DEFAULT_PERIODSIZE when 0; generateCycle outputs silence when cyclesize > fftsize/2 | CI smoke test (jackd dummy, gcc+clang rc 139), gdb backtrace | fixed (ci/github-actions) |
| F30 | M | src/main.cpp:48 / mainwindow.cpp unixSignal | `--nogui` long option mapped to 'n' (has_arg 0) → `atoi(NULL)` in the nfrag case → SIGSEGV; with `-g` the hidden window ignores SIGTERM (closeAllWindows skips hidden windows) → only SIGKILL ends it. Fix: map to 'g'; on SIGINT/SIGTERM with noGui close (accept, no dialog) + quit | follow-up from crosscheck (old bug), run test | fixed (fix/followups) |
| F31 | M | src/midicontrollable.h MidiControllable::setValRT / modularsynth.cpp load | Integer slider values from patch files (ISlider, LSlider) and presets are stored unchecked. Out of range → analog memory `cells = 1 << cell2n` past its 2^20 buffer (heap overflow), sequencer `bpm << 4` divisor 0 (SIGFPE), VCO subharmonic 0 (division by zero, inf frequency). Fix: setValRT clamps to min..max (S28), load warns | review after S27 (same pattern) | fixed PR #18 |
| F32 | M | src/midicontrollable.cpp MidiControllableFloat::setValRT / setNewMin / setNewMax, modularsynth.cpp load | Float slider values (FSlider lines, presets) and the user min/max in FSlider/Parameter lines are stored unchecked. Out of range → Delay `ofs = read_ofs - delay_frames` far outside its 16384-frame buffer (delay 100000: SIGSEGV); log sliders give exp() = inf. Fix: setValRT and setNewMin/Max clamp to the module's min..max (S29), load warns. 4 demos warn (VCO PW 0 < 0.1, PW gain 0: same sound, VCO limits pw to 0.1..0.9 itself) | follow-up of F31 (user request) | fixed PR #20 |
| F33 | C | src/m_bitgrind.cpp generateCycle / constructor | Bit Grinder: `activebits = bits + bitsMod * cv` unchecked → shift `26 - activebits` negative or ≥ 32 (UB) when > 26 or < -5 (bits 24, mod 1, CV 5 → shift -3); activebits 0 → output `1/0` = inf (reachable in slider range: bits 1, mod -1, CV 1); large CV → float→int overflow (UB). Input > 64 V → `int(sval * 2^24)` overflow (UB). `sval` (malloc) and `samplecounter` never initialized → garbage read before the first sample. Fix: clamp activebits 1..26 as float, input ±64 V, calloc + init (S30). Not fixed (sound change, ask user): one samplecounter shared by all poly voices, so with poly > 1 voices are sampled unevenly | F32 review, UBSan run | fixed PR #21 |
| F34 | M | src/m_vcpanning.cpp:37 constructor | `q = 2.0 / (poly - 1)` divides by zero at poly 1 (the default) → q = inf. q is unused at poly 1 (one voice, pos 0), so no audible effect; UBSan float-divide-by-zero. Fix: q = 0 for poly 1 (S31) | UBSan demo run (T68) | fixed PR #22 |
| F35 | L | src/m_bitgrind.cpp generateCycle | One sample counter shared by all poly voices: with poly 2 at rate 0.25 voice 0 is sampled at 2× rate, voice 1 never (stays 0). Surplus above one frame is kept: after rate 6 for 1 s, rate 0.1 still samples every frame for the next second. Fix: counter per voice, surplus capped (S32); poly 1 at rates ≤ 1 unchanged | F33 follow-up (user request) | fixed PR #23 |
| F36 | C | src/notelist.cpp deleteNote / pushNote (mono note list, poly 1) | Deleting the first note wrote `next[-1]`, deleting the last `prev[-1]`: overwrites the end of notesPressed[] (notes 125–128 read as pressed) and corrupts the list; random push/delete hangs reset() ("All voices off", audio thread) in an endless loop. pushNote had no range check (ALSA note 0..255 → notesPressed[200]). Fix: plain doubly linked unlink, range check (S33) | UBSan sweep with MIDI notes (T69), 23 of 101 demos at poly 1 | fixed PR #23 |
| F37 | C? | GUI (unknown) | User report: a wrong mouse click sometimes ends ams (long standing, not reproducible, exact click unknown). No core dump kept on the host. To investigate with the Qt6 port (B4) or when a backtrace is available: user runs ./tmp/ams-gdb.sh (gdb under pw-jack, log on crash) or apport with unpackaged=true | user report 2026-12-19 | open |

## Build system

| ID | Rank | Location | Description | Status |
|----|------|----------|-------------|--------|
| B1 | B | src/Makefile.am | out-of-tree build: `translations/` dir not created → lrelease fails | fixed 21384e1 |
| B2 | B | src/Makefile.am `$(translations)` rule | `.ts` depend on all sources; any source edit runs `lupdate` → rewrites tracked `.ts` in-tree, fails out-of-tree (relative paths) | fixed 21384e1 |
| B3 | B | configure.ac | stale `-march=i486/pentium/pentium4` options; `-ffast-math` default. User: drop -ffast-math + set FTZ/DAZ per audio thread; $host_cpu, no CPU flags (32-bit x86: -msse -mfpmath=sse) | fixed 174e849 |
| B4 | B | configure.ac | Qt5 only (Qt4 option dead); no Qt6 path. Step 1 (S34, branch qt6/prep-deprecated): Qt5 build free of API removed in Qt6 (setMargin, QRegExp, QMatrix, QGLWidget), Qt5OpenGL dropped. Step 2 open: Qt6 configure path + CI job, mouse/wheel event API | step 1 done, step 2 open |
| B5 | M | src/m_vocoder.h | `<ccomplex>` deprecated in C++17 → `<complex>` | fixed c368de6 |

## Minor / cleanup

| ID | Location | Description | Source | Status |
|----|----------|-------------|--------|--------|
| M1 | src/mainwindow.cpp:107-138 | `Qt::Modifier + Qt::Key` enum arithmetic (deprecated) → `QKeySequence("Ctrl+X")` | clang | fixed c368de6 |
| M2 | src/midiwidget.cpp, ringbuffer.h | `MidiControllerKey` implicit copy-assign deprecated (user copy ctor) | gcc -Wdeprecated-copy | fixed c368de6 |
| M3 | ladspadialog.cpp:40,64,105,209; midicontrollable.cpp:223; m_lfo/m_noise/m_noise2/m_stereomix/m_wavout; synthdata.cpp:370,403,411,461 | 64→32-bit truncation | clang -Wshorten-64-to-32 | open |
| M4 | function.cpp:149; m_function.cpp:137,144; m_hysteresis.cpp:80; midiwidget.cpp:552; m_ladspa.cpp:56,107; scopescreen.cpp:148; synthdata.cpp:908 | variable shadowing (benign) | clang -Wshadow | open |
| M5 | port.cpp:96; mainwindow.cpp:19 | unused variable / constant | clang | fixed c368de6 |
| M6 | function.cpp:26,27,86,274; midicontrollable.cpp:53; modularsynth.cpp:936 | unused parameters | gcc | fixed c368de6 |
| M7 | modularsynth.cpp:1858,2154; m_vocoder.cpp:403; midiwidget.cpp:542; ladspadialog.cpp:122 | dead stores (ladspadialog now prints dlerror() text) | analyzer | fixed c368de6 |
| M8 | main.cpp:195-213 | `atoi/atof` on CLI args, no error check | clang-tidy cert-err34 | fixed (S24): -y > MAXPOLY overflowed [MAXPOLY] arrays |
| M9 | modularsynth.cpp:1544-1610, synthdata.cpp:690, ladspadialog.cpp:118,123, function.cpp:185,389, m_scmcv.cpp:87, m_scquantizer.cpp:79 | ignored return values (mostly fprintf/fclose) | clang-tidy cert-err33 | color file part fixed (S25): truncated/bad .acs gave colors 0 0 0 or partial load, failed save silent; also va_end missing, `%s` into char[2048] unbounded. Rest (debug fprintf(stderr), glob) left: no effect |
| M10 | m_vcdelay.cpp:84 | integer division in float context (constant, harmless) | clang-tidy | fixed (S26): named int constant, same result |
| M11 | various | 21 switch without default, 15 assignment-in-if, 13 pass-by-value params, 8 rand() use, 9 multilevel ptr→void* casts (clang-tidy recount 2026-12-19) | clang-tidy | combo part fixed (S27): patch/preset combo values unchecked → switch (waveForm etc.) found no case, module output not written. Rest: assignments in if all intended, enum switches complete (-Wswitch), pass-by-value GUI only, rand() intended (noise sound), ptr casts cosmetic → open, no effect |
| M12 | — | ~2000 implicit float/double/int conversions | clang -Wconversion | open |

## False positives / accepted

| ID | Location | Reason |
|----|----------|--------|
| FP1 | src/configdialog.cpp:335 | analyzer null `layout`; `configBox` always set in ctor |
| FP2 | src/main.cpp:284 | `MainWindow` leak — lives for program lifetime |
| FP3 | src/m_seq.cpp:75 | analyzer: uninitialized `gateTab[l1/8]`; loops consistent while seqLen ≤ 32 (see F4) |
| FP4 | m_advenv.cpp:204, m_dynamicwaves.cpp:286, scopescreen.cpp:120 | identical switch branches intentional (case 4 = default; SUM/DIFF computed in calcY) |

Raw reports (scratchpad, not committed): gcc/clang build logs, scan-report HTML, tidy.log.
