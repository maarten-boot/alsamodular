# AMS (AlsaModularSynth 2.2.1) — coding-error hunt plan

## Findings so far
- C++/Qt app, autotools, ~85 .cpp / 20k lines in `src/`, 481 commits, tree clean on `master`
- Existing `configure` run failed: needs Qt5 dev (only Qt6 installed)
- Missing dev headers too: fftw3, zita-alsa-pcmi (or clalsadrv), ladspa.h
- Available: g++, clang/clang++, clang-tidy-21, scan-build-21, run-clang-tidy; no cppcheck, no bear
- 3 files use Qt5-only APIs (QRegExp etc.) → Qt6 port would need code changes
- Compiler flags today: only `-Wall`, plus legacy `-march=i486/pentium` options in configure.ac
- 94G free on /tmp

## Steps
1. Setup: branch `analysis/static-check`, create `docs/planning/` (Plan, Spec, Tests, Conversation log)
2. Deps: you install Qt5 + fftw3 + zita-alsa-pcmi + ladspa dev packages (I give apt line) — decision: Qt5 now, Qt6 port later?
3. Baseline build with g++ out-of-tree (scratchpad), `-Wall -Wextra`; capture warnings
4. Second build with clang++ same flags + `-Weverything` subset (shadow, conversion, sign-compare, unused)
5. Generate `compile_commands.json` (via `intercept-build`/scan-build-py, bear absent)
6. Run `scan-build-21` (clang static analyzer): null deref, leaks, uninit, dead stores
7. Run `clang-tidy` checks: bugprone-*, clang-analyzer-*, cert-*, performance-*, selected modernize/readability
8. Optional: ASan/UBSan build + run app with demos (needs audio/JACK; maybe headless smoke only)
9. Triage: merge all reports, dedupe, rank (crash/UB > logic > leaks > style), write report in docs
10. Review report with you; pick fix batches
11. Fix in small commits per category; rebuild both compilers to verify no new warnings
12. Crosscheck Spec/Plan/code, write Handover.md

## Open questions
- Install deps system-wide OK, or prefer container?
- Scope: bugs only, or also Qt6 port / build-system cleanup (stale -march flags, deprecated jack_client_new)?
- Translations/demos out of scope?
