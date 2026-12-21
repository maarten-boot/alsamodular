# Spec — AMS static analysis & bug fixing

S1. Project builds with g++ (Qt5) without errors.
S2. Project builds with clang++ (Qt5) without errors.
S3. Build uses `-Wall -Wextra`; warnings captured per compiler in a report.
S4. Clang static analyzer (scan-build / analyze-build) run on full source; findings recorded.
S5. clang-tidy (bugprone, clang-analyzer, cert, performance) run with compile_commands.json; findings recorded.
S6. Findings triaged and ranked: crash/UB > logic > leaks > style; stored in `docs/planning/Findings.md`.
S7. Fixes only change behaviour where a defect is shown; one category per commit.
S8. After fixes: no new warnings vs. baseline on both compilers.
S9. Out of scope unless agreed: Qt6 port, build-system modernisation, translations, demos. Agreed 2026-12-16: B1/B2 Makefile.am fixes in scope; Qt6 later. Agreed 2026-12-17: B3 (configure.ac CPU flags, -ffast-math) in scope; B5 and cleanup M1, M2, M5, M6, M7 in scope; JACK session API kept; M3, M4, M8–M12 out of scope. Changed 2026-12-19 on user request: M8 (S24), M9 color files (S25), M10 (S26), M11 combo part (S27) and F31 (S28), F32 (S29), F33 (S30), F34 (S31), F35 (S32) and F36 (S33) in scope; M3, M4, M12 still out.
S10. Loading a malformed patch file never crashes or hangs; bad lines are skipped with a warning.
S11. Each fix is verified: rebuild with both compilers, and runtime check (headless) where the bug is reachable.

## Feature: beginner "just play" (branch feature/autoconnect, agreed 2026-12-18)
Model: ../software-synth-LMW (JUCE; opens ALSA "default" = PipeWire, plays with no setup).
S12. JACK: after activate, ams outputs out_0..out_n connect to the physical playback ports in order (as many as both have). Inputs are NOT auto-connected (would open the microphone: desktop privacy indicator, feedback risk).
S13. MIDI: "ams in" is subscribed to every hardware MIDI source (ALSA seq port type HARDWARE, readable + subscribable, not NO_EXPORT; not own client, not System; MIDI 2.0 clients: endpoint port 0 skipped). Keyboards plugged in later connect too (System Announce → GUI thread rescan; no seq calls in the audio thread). Software MIDI sources (e.g. VMPK, sequencers) are NOT auto-connected (user decision 2026-12-18: hardware only).
S14. Startup on a PipeWire desktop, no options needed (user decision 2026-12-18 "Both"; "playback only"):
  a. Without -A and when no JACK server answers (probe with JackNoStartServer), ams re-executes itself under pw-jack if PipeWire runs ($XDG_RUNTIME_DIR/pipewire-0) and pw-jack exists; guard env AMS_PWJACK prevents a loop. Otherwise it goes on as before.
  b. JACK client opened with JackNoStartServer unless -J (no jackd spawned that takes the card from the desktop).
  c. ALSA without -d/-C/-P: new read/write backend (zita-alsa-pcmi needs mmap, which the PipeWire/Pulse ALSA plugins lack): tries pcm "pipewire", "pulse", "default" (undefined plugins skipped), 2 outputs, playback only (no microphone). With -d/-C/-P: zita path as before; a device with 0 usable ports now fails instead of running silent.
  d. ams.desktop unchanged (a covers it).
S15. Starter patch: when ams starts without a patch file (and not under NSM), it loads demos/example_basic_vcf.ams (no LADSPA plugins needed) as an untitled patch: no file name, not in recent files; Save asks for a name.
S16. Switches: S12+S13 on by default; preference "Auto-connect audio and MIDI" (Misc tab, saved as AutoConnect 0/1) and command line --no-autoconnect (session only). S15 on by default; preference "Load starter patch at start" (StarterPatch 0/1). Turning auto-connect off never removes existing connections.

## Follow-ups (branch fix/followups, user chose 2026-12-18)
S17. Vocoder follows the JACK buffer size: when the cycle size changes at run time, the FFT state (fftsize = 4 × cycle size, buffers, FFTW plans) is rebuilt on the GUI thread (planning is not real-time safe) and swapped in under rtMutex. Until then a smaller cycle keeps playing; a larger one gives silence (F29 guard). One stderr line "vocoder: FFT size now N".
S18. `--nogui` (= `-g`) starts without GUI (was mapped to 'n' = --nfrag: atoi(NULL) segfault). SIGINT/SIGTERM end a --nogui ams cleanly (window closed + deleted, prefs saved, JACK closed; no save dialog).
S19. Window title with the starter patch: "example_basic_vcf.ams (starter, unsaved)" instead of "noname"; File → New, Open or Save replace it.
S20. CI workflow `sanitize` (manual, weekly Monday 04:17 UTC, and on PRs changing sanitize.yml or src/m_vocoder.*): ASan + UBSan build on ubuntu-24.04, smoke test as `build` plus --nogui and a JACK buffer size change (jack_bufsize 4096 → 256 → 1024) with vocoder_1; any sanitizer report or rc ≠ 124 fails.
S21. Vocoder "Bins/Channel" slider: range 1–999, independent of the cycle size at module creation (FFT size changes at run time, S17); generateCycle stays in range for any value (F27).
S22. Code style: `.clang-format` in repo root (LLVM base, 2-space indent, no tabs, 80 columns, function braces own line, pointer `*` to the name, includes not sorted). Applied only to changed lines (`git clang-format master`); no whole-tree reformat.
S23. CI workflow `format` (PRs changing src/**, .clang-format, format.yml): clang-format 21.1.8 (PyPI wheel, pinned by version + sha256, same version as local Ubuntu) runs `git clang-format --diff <PR base> HEAD -- src`; fails when a changed line is not formatted, with the fix command; untouched old lines are not checked.
S24. Numeric command line options are checked (M8): -p 16..MAXIMUM_PERIODSIZE, -n 1..64, -r 8000..384000, -i 0..MAX_CAPT_PORTS, -o 0..MAX_PLAY_PORTS, -y 1..MAXPOLY, -e 0..10 (number). Text after the number, empty value or out of range → "ams: invalid value '<v>' for --<option> (expected <range>)" on stderr, exit 1, before any audio or GUI start. `--help` shows the poly range.
S25. Color files (.acs, M9 part): Load Colors reads each value as 3 integers 0..255; a missing, non-numeric or out of range value → warning "Color file is damaged, colors not changed: <file>" and no color changes (all or nothing). Unknown words are skipped; words longer than 2047 chars do not overflow. A file without ColorPortFont sets port font = module font. Save Colors checks write and close errors → warning "Could not write color file (disk full?): <file>".
S26. VC Delay maximum tap (M10): named integer constant VCDELAY_MAX_TAP = MAX_VCDELAY_FRAMES / 2 - 3 (16381, exact); delay frames computed from it. No change in sound: same delay_frames for every slider value.
S27. Combo box values (M11 part): MidiControllable<int>::setValRT (shared with S28; was a MidiControllableNames override) keeps the value in 0..(items − 1), for every path that sets it (patch ComboBox line, presets incl. MIDI program change, GUI, MIDI). Patch load warns: "Patch: ComboBox value <v> out of range 0..<max>, using <clamped>: <line>". In-range values unchanged.
S28. Integer and LADSPA integer slider values (F31): MidiControllable<t>::setValRT keeps the value in min..max for every path that sets it (patch ISlider/LSlider lines, presets incl. MIDI program change, GUI, MIDI). Combo boxes (S27) use the same code. Patch load warns: "Patch: ISlider|LSlider value <v> out of range <min>..<max>, using <clamped>: <line>". In-range values unchanged. Float sliders: S29.
S29. Float slider values (F32): MidiControllableFloat::setValRT keeps the value in the module's min..max for every path that sets it (patch FSlider lines, presets incl. MIDI program change, GUI, MIDI); log sliders too (exp() overflow → max). The user min/max (FSlider s_min/s_max, Parameter lines, Set Min/Max buttons) is kept inside the same range. Patch load warns: "Patch: FSlider value <v> out of range <min>..<max>, using <clamped>: <line>"; no warning when the value is within one slider step of min/max (saved values can sit just past a bound by rounding). In-range values unchanged, except values within one step past min/max are set to the bound.
S30. Bit Grinder (F33): active bits = Bits + Bits VC modulation × Bits VC, kept in 1..26 (as float, before conversion; NaN → 1), so shifts stay in 0..25 and the 1/bits offset is finite. Input kept in −64..63.999 V (NaN → −64) before the 2^24 scaling. Sample-hold values and sample counter start at 0. In range (1..26 bits, |input| < 64 V) the output is unchanged, bit for bit.
S31. VC Panning (F34): the voice spacing is computed without division by zero at polyphony 1; voice positions unchanged for every polyphony.
S32. Bit Grinder sample-and-hold (F35): each voice has its own sample counter; at most one sample per frame, the surplus above one frame is dropped. Poly 1 with rate factor ≤ 1: output unchanged.
S33. Mono note list (F36, poly 1 last-note priority): note on/off in any order keeps a consistent list (last pressed note held = current note), never writes outside its arrays; note numbers outside 0..128 are ignored by the list.

## Qt6 port, step 1 (branch qt6/prep-deprecated, B4)
S34. Qt5 build without Qt API that Qt6 removes: configure adds `-DQT_DISABLE_DEPRECATED_BEFORE=0x060000` to the Qt5 flags and needs Qt5 >= 5.4. Replaced: QLayout::setMargin → setContentsMargins (same margins), QRegExp → QRegularExpression (quoted names in patch tags Tab/Frame/Parameter/PresetName, same parse), QMatrix → QTransform (Canvas), QGLWidget → QOpenGLWidget (scope screen, painted in paintGL, black background as before). Qt5OpenGL library no longer needed (configure, CI packages). No change in sound, patch format or look. Not in step 1: mouse/wheel event API (pos/globalPos still in Qt6), Qt6 configure path (step 2).


## Built-in keyboard (branch feature/builtin-keyboard, user 2026-12-21)
S35. On-screen keyboard for testing without VMPK or a hardware keyboard.
  a. Shown as a dock at the bottom of the main window (can be floated or closed). View → "&Keyboard" (checkable, Ctrl+K) shows/hides it; state saved in the preferences file as `ShowKeyboard 0/1`, default shown. Not created with --nogui.
  b. Sends real MIDI through its own ALSA sequencer client "<name> Keyboard" (e.g. "ams_1 Keyboard"), output port "keyboard", connected to "<name> Midi:ams in" at start. So the notes take the same path as any MIDI source (channel filter, MIDI learn, poly/mono handling); no new code in the audio thread. The user may disconnect it or connect it elsewhere (aconnect, qpwgraph). No ALSA sequencer → keyboard disabled with a tooltip.
  c. Mouse: press on a key = note on, release = note off; dragging over keys plays each key in turn (old note off, new note on).
  d. Computer keyboard, only while the keyboard has focus (click it; a blue frame shows focus): QWERTY letter rows like trackers: Z S X D C V G B H N J M = base octave C..B, Q 2 W 3 E R 5 T 6 Y 7 U = next octave, I 9 O 0 P = C..E above. Key repeat ignored. Ctrl/Alt shortcuts keep working.
  e. Controls: Octave (lowest C shown on the left, C-1..C8, default C3 = note 48; also Page Up/Page Down), Velocity 1..127 (default 100), Channel 1..16 (default 1), "All notes off" button (note off for held keys + CC 123 on the channel). The number of octaves shown follows the window width (key width ≥ 14 px), never beyond note 127.
  f. No hanging notes: held notes are released when the keyboard loses focus, is hidden, the octave or channel changes, or ams closes.
  g. Colours: white keys #FFFFFF, black keys #000000, black outlines; pressed white key #1F4E9C with white label, pressed black key #8AB4F8; C keys labelled (C3, C4 …) in black. All pairs ≥ 7:1 (AAA).
