# Spec — AMS static analysis & bug fixing

S1. Project builds with g++ (Qt5) without errors.
S2. Project builds with clang++ (Qt5) without errors.
S3. Build uses `-Wall -Wextra`; warnings captured per compiler in a report.
S4. Clang static analyzer (scan-build / analyze-build) run on full source; findings recorded.
S5. clang-tidy (bugprone, clang-analyzer, cert, performance) run with compile_commands.json; findings recorded.
S6. Findings triaged and ranked: crash/UB > logic > leaks > style; stored in `docs/planning/Findings.md`.
S7. Fixes only change behaviour where a defect is shown; one category per commit.
S8. After fixes: no new warnings vs. baseline on both compilers.
S9. Out of scope unless agreed: Qt6 port, build-system modernisation, translations, demos. Agreed 2026-12-16: B1/B2 Makefile.am fixes in scope; Qt6 later. Agreed 2026-12-17: B3 (configure.ac CPU flags, -ffast-math) in scope; B5 and cleanup M1, M2, M5, M6, M7 in scope; JACK session API kept; M3, M4, M8–M12 out of scope.
S10. Loading a malformed patch file never crashes or hangs; bad lines are skipped with a warning.
S11. Each fix is verified: rebuild with both compilers, and runtime check (headless) where the bug is reachable.
