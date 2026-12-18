# Conversation 2026-12-18

- Resumed after /clear. Branch analysis/static-check pushed (1315a3d). No CI, no releases.
- User asked how to test on Ubuntu 24.04 → gave apt packages, build, run via pw-jack, per-test GUI/listen/CPU steps.
- Added those steps to Tests.md ("Manual checks on Ubuntu 24.04").
- User asked: make ams play like ../software-synth-LMW (JUCE; plays on desktop default with no setup). Decisions: all of a–d, auto-connect on by default, new branch feature/autoconnect.
- Found: zita-alsa-pcmi needs mmap; PipeWire/Pulse ALSA plugins lack it → ALSA fallback could not play on a PipeWire desktop. User chose "Both": re-exec under pw-jack + new ALSA read/write backend; ALSA fallback playback only (no mic).
- Implemented S12–S16; JACK inputs not auto-connected (mic). Desktop file left unchanged (re-exec covers it). Man page updated.
- Tests T40–T49 PASS (fake hardware MIDI client; file-plugin ALSA config for silent render). Note: first JACK test sent fake notes to the real speakers (short beeps); later runs silent.
- Crosscheck #7: Spec S12–S16 vs code match; notes (starter needs install, hot-plug while synthesis runs) in Plan 25; Handover.md rewritten.
- VMPK for testing: software port, not auto-connected; user decided 2026-12-18: keep auto-connect hardware only (Spec S13, T50 note).
- PR #2 and PR #1 merged (master 10f3eaf). Local master had no upstream → set to origin/master, fast-forwarded.
- CI proposed and set up on branch ci/github-actions (.github/workflows/build.yml); untested on GitHub yet (T51).
- User rule: pin GitHub Actions to commit SHA, latest workable version → checkout v7.0.1, upload-artifact v7.0.2 pinned; persist-credentials false.
- CI run 1 (2088cef, c44b749): builds OK both compilers; smoke step aborted by bash -e on first rc 124 (script bug). Fixed with '|| rc=$?', jackd --no-realtime; logic simulated locally under bash -e.
- CI run 2 (e215918): smoke step works. 11/12 rc 124 both compilers; demos/vocoder_1 segfault (rc 139) gcc + clang on runner. Not reproduced here (pw-jack, no-seq, quantum 1024/44100 all OK). Runner: jackd dummy, no /dev/snd/seq, other CPU (FFTW SIMD at runtime). Added gdb backtrace on failure to CI.
- CI run 3 (d6632bd): gdb backtrace → M_vocoder::generateCycle m_vocoder.cpp:281 in JACK thread. Cause F29: cyclesize 0 at vocoder creation under jackd (first callback later than patch load) → fftsize 0 → unsigned wrap. Fixed: initJack sets cyclesize from jack_get_buffer_size, vocoder fallback 1024, silence guard when cyclesize > fftsize/2.
- CI run 4 (d8da272): green, 12/12 smoke runs gcc + clang incl. vocoder_1. T51, T52 PASS. PR #3 ready to merge.
- PR #3 merged (master e8ed0a9); CI green on master (50302274372). Handover + Plan next steps updated on branch docs/handover-after-ci.
