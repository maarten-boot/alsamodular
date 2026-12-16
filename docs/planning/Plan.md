# AMS (AlsaModularSynth 2.2.1) — coding-error hunt plan

Branch: `analysis/static-check` (dev branch on github.com/maarten-boot/alsamodular; user pushes, Claude read-only).
Details per bug: `Findings.md`. Tests: `Tests.md`. Snapshot for new session: `Handover.md`.

## Status (crosscheck 2026-12-16)
1. [done] Branch + docs/planning
2. [done] Deps installed system-wide by user (Qt5, fftw3, zita-alsa-pcmi, ladspa-sdk). Qt5 for now.
3. [done] g++ out-of-tree build `-Wall -Wextra` (needs B1 workaround)
4. [done] clang++ build with extra warnings
5. [done] compile_commands.json via `intercept-build` (llvm-21)
6. [done] clang static analyzer via `analyze-build` (scan-build equivalent, no -j)
7. [done] clang-tidy (bugprone, clang-analyzer, cert, performance)
8. [not done] ASan/UBSan build — headless run proven possible (offscreen + pw-jack), so now feasible
9. [done] Triage → Findings.md (F1–F21, B1–B5, M1–M12, FP1–FP4)
10. [ongoing] Review with user, pick batches
11. [ongoing] Fixes: F1 (a7bba16), F2/F3 (e5ecfe9), F4/F5/F14–F21 (9fdb07f)
12. [done] Crosscheck #1 + Handover.md

## Next steps
- Done: F6–F11 (078e435, 6ef3b5f, b6245ef), B1/B2 (21384e1)
- Manual GUI checks pending: T15 (F1), T18 (F7), T19 (F8), T22 (F11)
- F12 / F13 verify intent before changing
- Optional: ASan/UBSan build, load all demos + testdata headless
- Then M-items only if user wants cleanup

## Open questions
- Qt6 port: later (user, 2026-12-16). B4; 3 files use QRegExp etc.
- B3 (stale -march flags, -ffast-math default), deprecated JACK session API: in scope?
- Translations/demos: out of scope (assumed)
