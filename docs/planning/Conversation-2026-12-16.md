# Conversation 2026-12-16

- User asked: inspect repo, look for coding errors, plan first; use clang next to default compiler.
- Inspected: autotools C++/Qt5 app, ~20k lines. configure failed: no Qt5/fftw3/zita-alsa-pcmi/ladspa dev pkgs. Only Qt6 installed.
- Tools available: g++, clang++, clang-tidy-21, scan-build-21. No cppcheck/bear.
- Plan written (Plan.md). User mentioned moving repo to own GitHub + fork for dev; meaning unclear (asked: branch / org fork / new repo). Unanswered; working on local branch `analysis/static-check`, nothing pushed.
- No CI, no releases → CI cleanup rule N/A.
- User: "Start the plan". Step 1 done (branch + docs). Step 2 needs user to install deps (sudo).
- User: dev branch (not fork). User pushes to GitHub; Claude read-only via gh.
- Deps installed by user. gcc + clang builds OK (needed workaround B1). Analyzer + clang-tidy run.
- Findings.md written: 13 confirmed bugs (F1-F13), 5 build (B1-B5), cleanup M1-M12, FP1-FP4.
- User: fix m_seq note_len first → F1 fixed (note_len = 0). Found B2 (lupdate rule) while rebuilding; build `make ams` only.
- User: note all bugs in findings.
- F2/F3 fixed: placeholders return 0 / empty temp (DoOnce lacks overrides so pure virtual not possible). CLAUDE.md now: max -j2.
- Patch-file input fixed (F4, F5) plus new F14–F21 found in loader. Verified old binary crash/hang vs fixed. Test patches in docs/planning/testdata.
- User: crosscheck + handover. Crosscheck: clean clang rebuild 515→499 warnings, no new. Docs updated (commit ids, S10/S11, test status, plan status). Handover.md written.
- After /clear: continued from Handover. Fixed F6 (self-assign), F7 (missing break), F8 (port font colour stored in module font; default copy only when file lacks ColorPortFont). gcc+clang build OK. F11 re-analysed: params are references → ctor resets M_scope values (triggerMode 1→0); intent question for user.
- F9 (always-true function-pointer check removed), F10 (mutex_init `!= 0`). Builds OK, headless run rc 124.
- User: F11 keep continuous; fix B1/B2; Qt6 later. F11 fixed (M_scope sets TRIGGERMODE_CONTINUOUS, ctor reassignments removed). Explained B1/B2.
- B1 fixed (MKDIR_P in .ts.qm rule), B2 fixed (no .ts→sources dep; new `make update-translations` maintainer target). Fresh out-of-tree build with plain make OK, touch+make no lupdate.
