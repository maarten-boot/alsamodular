# Tests

T1 (S1). `./configure CXX=g++ && make` in out-of-tree build dir → exit 0, binary `src/ams` exists.
T2 (S2). `./configure CXX=clang++ && make` → exit 0.
T3 (S3). Warning logs `build-gcc.log`, `build-clang.log` exist; counts recorded in Findings.md.
T4 (S4). `scan-build-21 make` completes; HTML report dir present; bug count recorded.
T5 (S5). `run-clang-tidy -p <build>` completes; output saved; count per check recorded.
T6 (S6). Findings.md lists every analyzer finding with file:line, rank, verdict.
T7 (S7). Each fix commit touches one category; app starts (`ams --help` / headless smoke).
T8 (S8). Rebuild with both compilers; warning count ≤ baseline, no new warning IDs.
