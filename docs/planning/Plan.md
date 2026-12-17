# AMS (AlsaModularSynth 2.2.1) — coding-error hunt plan

Branch: `analysis/static-check` (dev branch on github.com/maarten-boot/alsamodular; user pushes, Claude read-only).
Details per bug: `Findings.md`. Tests: `Tests.md`. Snapshot for new session: `Handover.md`.

## Status (crosscheck #3 2026-12-17)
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
11. [ongoing] Fixes: F1 (a7bba16), F2/F3 (e5ecfe9), F4/F5/F14–F21 (9fdb07f), F6–F8 (078e435), F9/F10 (6ef3b5f), F11 (b6245ef), B1/B2 (21384e1), F22–F25/F27/F28 (9bffbf3), F13 (c826b0f); F12 closed no change
12. [done] Crosscheck #1 + Handover.md
13. [done] Crosscheck #2 + Handover.md (no new warnings; S1–S11 met except pending manual GUI checks)
14. [done] Crosscheck #3 after F13 + sanitizer fixes: clean gcc/clang rebuilds, no new warnings, analyzer on changed files only pre-existing M7; S1–S11 met except manual GUI/listen checks and F26

## Next steps
- F26 (deferred by user): Function module table never filled; design: rebuild `f` from `point` data in updateFunction
- Manual checks pending (user): GUI T15 (F1), T18 (F7), T19 (F8), T22 (F11); listen vocoder_1 freq/pitch shift (F25/F27) and v8 sequencer aux outs (F28)
- Then M-items only if user wants cleanup (M7 dead stores still reported by analyzer)
- Push: commits after b0180bc wait for user

## Open questions
- Qt6 port: later (user, 2026-12-16). B4; 3 files use QRegExp etc.
- B3 (stale -march flags, -ffast-math default), deprecated JACK session API: in scope?
- Translations/demos: out of scope (assumed)
