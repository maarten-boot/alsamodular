# Tests

T1 (S1). `./configure CXX=g++ && make` in out-of-tree build dir → exit 0, binary `src/ams` exists.
T2 (S2). `./configure CXX=clang++ && make` → exit 0.
T3 (S3). Warning logs `build-gcc.log`, `build-clang.log` exist; counts recorded in Findings.md.
T4 (S4). `scan-build-21 make` completes; HTML report dir present; bug count recorded.
T5 (S5). `run-clang-tidy -p <build>` completes; output saved; count per check recorded.
T6 (S6). Findings.md lists every analyzer finding with file:line, rank, verdict.
T7 (S7). Each fix commit touches one category; app starts (`ams --help` / headless smoke).
T8 (S8). Rebuild with both compilers; warning count ≤ baseline, no new warning IDs.

## Patch-file input (F4, F5, F14–F21)
Run: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 6 pw-jack <build>/src/ams -J <patch>`; rc 124 = still running after timeout = OK.
T9 (F4/F20). `testdata/case-c1.ams` (seq length 1000): old segfault (139); fixed → warning "sequencer length 1000 outside 1..32", rc 124.
T10 (F5). `testdata/case-c2.ams` (`Module 1`): old Qt ASSERT abort (134); fixed → "expected 5 fields", rc 124.
T11 (F17). `testdata/case-c3.ams` (`Program 999 1`): old abort (134); fixed → "program 999 outside 0..127", rc 124.
T12 (F15). `testdata/case-c4.ams` (#PARA# without #ARAP#): old hangs (killed 137); fixed → rc 124, GUI up.
T13 (F5–F21). `testdata/malformed-patch.ams`: every bad line gives a warning, no crash.
T14 (regression). `demos/JungleBird.ams` loads as before (stops at LADSPA-missing dialog when cmt plugin absent).
