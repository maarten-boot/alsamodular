# AMS (AlsaModularSynth 2.2.1) — coding-error hunt plan

Branch: `analysis/static-check` (dev branch on github.com/maarten-boot/alsamodular; user pushes, Claude read-only).
Details per bug: `Findings.md`. Tests: `Tests.md`. Snapshot for new session: `Handover.md`.

## Status (crosscheck #6 2026-12-17)
1. [done] Branch + docs/planning
2. [done] Deps installed system-wide by user (Qt5, fftw3, zita-alsa-pcmi, ladspa-sdk). Qt5 for now.
3. [done] g++ out-of-tree build `-Wall -Wextra` (needs B1 workaround)
4. [done] clang++ build with extra warnings
5. [done] compile_commands.json via `intercept-build` (llvm-21)
6. [done] clang static analyzer via `analyze-build` (scan-build equivalent, no -j)
7. [done] clang-tidy (bugprone, clang-analyzer, cert, performance)
8. [done] ASan/UBSan build + headless run of all demos/testdata → F22–F28 (T27); F22–F25, F27, F28 fixed 9bffbf3
9. [done] Triage → Findings.md (F1–F21, B1–B5, M1–M12, FP1–FP4)
10. [ongoing] Review with user, pick batches
11. [ongoing] Fixes: F1 (a7bba16), F2/F3 (e5ecfe9), F4/F5/F14–F21 (9fdb07f), F6–F8 (078e435), F9/F10 (6ef3b5f), F11 (b6245ef), B1/B2 (21384e1), F22–F25/F27/F28 (9bffbf3), F26 (f2dd773), B3 (174e849), F13 (c826b0f), B5/M1/M2/M5/M6/M7 (c368de6); F12 closed no change
12. [done] Crosscheck #1 + Handover.md
13. [done] Crosscheck #2 + Handover.md (no new warnings; S1–S11 met except pending manual GUI checks)
14. [done] Crosscheck #3 after F13 + sanitizer fixes: clean gcc/clang rebuilds, no new warnings, analyzer on changed files only pre-existing M7; S1–S11 met except manual GUI/listen checks and F26
15. [done] Crosscheck #4 after F26: clean gcc/clang rebuilds, no new warnings, analyzer clean on F26 files, full ASan/UBSan run (107 patches) no reports; S1–S11 met except manual GUI/listen checks
16. [done] Crosscheck #5 after B3: fresh out-of-tree gcc/clang configure + build OK; full analyzer run on fresh compile DB = baseline minus F2/F3, no new; full ASan/UBSan run without -ffast-math clean; Spec S9 records B3 agreement
17. [done] User decisions 2026-12-17: JACK session API keep; B5 fix; cleanup M1, M2, M5, M6, M7 only. Fixed c368de6: gcc/clang warnings only removed, none new; analyzer clean on M7 files; headless demos rc 124
18. [done] Crosscheck #6 after c368de6: clean gcc/clang rebuilds (-Wall -Wextra) rc 0, none new vs baseline; left per compiler only 3 JACK session deprecation warnings (kept, S9). S7 note: c368de6 groups B5 + M-items as one cleanup category; only output change is dlerror text in LADSPA load error

## Feature: beginner auto-connect (branch feature/autoconnect, Spec S12–S16)
19. [done] JACK out auto-connect to physical playback (S12); JackNoStartServer unless -J (S14b)
20. [done] ALSA MIDI hardware sources auto-subscribe + hot-plug via System Announce (S13)
21. [done] Re-exec under pw-jack when no JACK server (S14a); ALSA read/write desktop backend pipewire/pulse/default, playback only (S14c); zita 0-port device = error
22. [done] Starter patch example_basic_vcf.ams, untitled (S15)
23. [done] Preferences AutoConnect / StarterPatch, Misc tab; --no-autoconnect (S16)
24. [done] Tests T40–T49 (automated part PASS); gcc+clang clean builds, no new warnings; analyzer no new on changed files; man page
25. [done] Crosscheck #7 (2026-12-18, after aeca5b2): Spec S12–S16 vs code match (diff reviewed); gcc/clang clean builds no new warnings; T40–T49 PASS. Notes: starter patch read from installed DEMOFILEPATH (needs `make install`); MIDI hot-plug reaches the GUI only while synthesis runs (pipe written from call_modules), queued until Start otherwise; JACK inputs deliberately not connected (S12)
26. [done] PRs: #2 feature/autoconnect → analysis/static-check, #1 analysis/static-check → master, both merged 2026-12-18 (master 10f3eaf). Manual T50 still open (user)
28. [done] F29 vocoder_1 segfault on CI (JACK cyclesize 0 at module creation; buffer growth guard) fixed; CI rerun to confirm (T52)
27. [done] CI (green run 50299199518; PR #3 ready to merge): branch ci/github-actions, .github/workflows/build.yml (gcc+clang build Ubuntu 24.04, JACK dummy smoke test, log artifact on failure 7 days). User pushes + opens PR; first run to verify (T51)

## Follow-ups (branch fix/followups, Spec S17–S20)
29. [done] --nogui mapping + clean quit on SIGTERM without GUI (S18, F30)
30. [done] Starter patch window title (S19)
31. [done] Vocoder FFT rebuild on JACK buffer size change (S17)
32. [done] CI sanitize workflow, manual + weekly + PRs touching it/vocoder (S20); T56 PASS run 50377967820 (PR #6)

## Fix: command line numbers (branch fix/cli-args, Spec S24)
33. [done] M8: -p/-n/-r/-i/-o/-y/-e parsed with strtol/strtod + range check, error + exit 1 (main.cpp); man page notes limits. `-y 200` crashed before (rc 139). T61 PASS

## Fixes on user request 2026-12-19
34. [done] M9 color files (S25, T62, PR #14)
35. [done] M10 VC Delay max tap constant (S26, T63, PR #16)
36. [done] M11 combo box range (S27, T64, PR #17)
37. [done] F31 int/LADSPA-int slider range, clamp in MidiControllable<t>::setValRT (S28, T65, PR #18)
38. [done] Crosscheck Spec/Plan/code after PR #18 (docs/crosscheck-f31)
39. [done] F32 float slider range, clamp in MidiControllableFloat::setValRT + setNewMin/Max (S29, T66, PR #20); PR #19 CI ids in T65
40. [done] F33 Bit Grinder shift/overflow/uninit (S30, T67, PR #21); PR #20 CI ids in T66
41. [done] UBSan sweep over all demos (T68): one finding, F34 VC Panning poly 1 division by zero (S31, PR #22); PR #21 CI ids in T67
42. [done] UBSan sweep with MIDI notes (T69): F36 mono note list fixed (S33, T70); F35 Bit Grinder counter per voice (S32, T71) (PR #23)
43. [done] Crosscheck Spec/Plan/code after PR #23 (docs/crosscheck-f36); PR #22/#23 CI ids in T68/T69

## Qt6 port (B4; user 2026-12-19: step 1 now)
44. [done] Step 1, branch qt6/prep-deprecated (S34, T72–T74): Qt5 build with QT_DISABLE_DEPRECATED_BEFORE=0x060000; setMargin → setContentsMargins, QRegExp → QRegularExpression, QMatrix → QTransform, QGLWidget → QOpenGLWidget; Qt5OpenGL dropped; Qt5 >= 5.4. PR #24 CI ids in T69
45. [todo] Step 2: configure option --with-qt6 (Qt6Core/Gui/Widgets/OpenGLWidgets), Qt6 CI job (build + smoke), mouse/wheel events (position()/globalPosition()/angleDelta()), check old-style SIGNAL/SLOT strings at run time (warnings "No such signal"), Qt5 stays default until GUI tests pass. F37 review of mouse handlers here


## Built-in keyboard (user 2026-12-21; branch feature/builtin-keyboard, Spec S35)
46. [done] Diagnosis of "no sound with VMPK" (./tmp/ams-diag.sh, user log 2026-12-21): ams audio fine (to the Bluetooth default sink), VMPK not connected to ams in (software source, S13) and playing its own built-in synth
47. [done] On-screen keyboard dock (src/pianokeyboard.*, MainWindow::createKeyboard): own ALSA client "<name> Keyboard" connected to ams in; mouse, QWERTY keys, octave/velocity/channel, all notes off, View → Keyboard (Ctrl+K), ShowKeyboard pref. T75–T78 PASS, T79 manual; PR #25 CI ids in T74

## Next steps
State 2026-12-21: PR #1–#25 merged (master 1e5375e), CI green, no releases. Built-in keyboard on feature/builtin-keyboard (PR next; its CI ids go into the next branch).

Manual tests (user):
- T50 auto-connect on Ubuntu 24.04 (USB keyboard; VMPK needs manual connect) (S12–S16)
- T55 start without patch: starter title + save behaviour (S19)
- T57 GUI part: vocoder Bins/Channel slider max 999 (S21)
- T15 (F1), T18 (F7), T19 (F8), T22 (F11), T39 shortcuts (M1/M7)
- Listen: vocoder_1 (F25/F27, T30), example_function (F26, T31), v8 sequencer aux outs (F28, T32); sanitizer parts PASS
- T36 reverb-tail CPU load (B3), needs LADSPA plugins
- T65 GUI part: ./tmp/testing/ams with slider-range-test.ams (README there); optional LSlider case with a LADSPA int port
- T73 GUI part: Scope module in a real session (trace, resize, trigger modes, CPU)
- T79 built-in keyboard in a real session (S35)

Deferred (not started):
- Qt6 port step 2 (item 45), include F37 (GUI crash on mouse click); .ts translations for new strings
- M3, M4, M12 (decided 2026-12-17: not now). Done: M8 S24, M9 color files S25 (PR #14), M10 S26 (PR #16), M11 combo range S27 (PR #17), F31 int slider range S28 (PR #18), F32 float slider range S29, F33 Bit Grinder S30, F34 VC Panning S31, F35/F36 S32/S33. Rest of M9/M11 no effect
- M11 size: 21 switch without default, 15 assignment-in-if, 16 pass-by-value params (clang-tidy counts); rand() 20 lines in m_lfo, m_vcf, m_noise, m_noise2 (audio noise: intended, swap would change sound); multilevel ptr→void* casts few
- Full reformat only if ever wanted: one commit + .git-blame-ignore-revs, no open branches

Open: F37 GUI crash on a wrong mouse click (user report, not reproducible): user runs ./tmp/ams-gdb.sh to catch a backtrace; else review with the Qt6 port (B4).

User decision: make `format` a required check in branch protection (GitHub setting).

## Open questions
- Qt6 port: later (user, 2026-12-16). B4; 3 files use QRegExp etc.
- Decided 2026-12-17: JACK session API keep as is; M3, M4, M8–M12 not now
- Translations/demos: out of scope (assumed)
