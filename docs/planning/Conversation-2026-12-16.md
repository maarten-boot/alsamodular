# Conversation 2026-12-16

- User asked: inspect repo, look for coding errors, plan first; use clang next to default compiler.
- Inspected: autotools C++/Qt5 app, ~20k lines. configure failed: no Qt5/fftw3/zita-alsa-pcmi/ladspa dev pkgs. Only Qt6 installed.
- Tools available: g++, clang++, clang-tidy-21, scan-build-21. No cppcheck/bear.
- Plan written (Plan.md). User mentioned moving repo to own GitHub + fork for dev; meaning unclear (asked: branch / org fork / new repo). Unanswered; working on local branch `analysis/static-check`, nothing pushed.
- No CI, no releases → CI cleanup rule N/A.
- User: "Start the plan". Step 1 done (branch + docs). Step 2 needs user to install deps (sudo).
