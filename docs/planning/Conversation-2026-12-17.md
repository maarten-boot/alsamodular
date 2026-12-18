# Conversation 2026-12-17

- User: fix F22–F25, F26 later; commit when sanitizer run clean. First F22 fix failed to compile (protected ~Module; rc printing bug hid it) → delete via ~QWidget. Second issue: ~MainWindow clearConfig empties listModule → delete all Module children.
- New F27 (vocoder channel map UB/overflow) found after F24 fix; fixed. New F28 (v8seq aux index −8); user: hold last aux values.
- Full ASan/UBSan run: only F26 left. Committed 9bffbf3.
- Peer session (Brisbane) sent a mini-daw todo by mistake; told it wrong session, it withdrew. Nothing changed.
- Crosscheck #3: clean gcc/clang rebuilds rc 0, warnings unique gcc 14→12, clang 139→122 vs baseline, none new; analyzer on changed files only M7. Tests.md reordered (T22/T26 back in logic section), T7/T8 updated. Plan/Handover updated.
- User pushed. F26 fixed (f2dd773): Function::updateTable fills f from points (output = −y; Linear mode = identity; old files map as Qt3), sentinel-guarded index. Builds OK, no new warnings, function demos clean under ASan/UBSan.
- User pushed. Crosscheck #4: clean rebuilds, no new warnings (gcc 14→11, clang 138→121 unique vs baseline), analyzer clean on F26 files, full ASan/UBSan run 107 patches no reports. Findings table reordered (F22–F28 after F21). Docs + Handover updated.
- User pushed. B3: user chose drop -ffast-math + FTZ/DAZ per audio thread, $host_cpu minimal flags. Fixed 174e849. autoreconf, clean rebuilds, no warning change, FTZ test OK, full ASan/UBSan run no reports. Reverb CPU check needs LADSPA plugins (T36).
- User pushed. Crosscheck #5: fresh out-of-tree gcc/clang configure+build OK; full analyzer on fresh compile DB = baseline minus F2/F3; Spec S9 now records B3 agreement; Tests T4/T23 updated. Found Plan.md item 14 lost by an earlier regex edit (\115 → "M"); restored from 6766549. Plan/Handover updated.
- After /clear: user pushed. Decisions: JACK session API keep; B5 fix; cleanup M1, M2, M5, M6, M7. Fixed c368de6 (QKeySequence strings, defaulted MidiControllerKey copy ops, unused vars/params unnamed, dead stores removed, dlerror text printed). gcc/clang warnings only removed; analyzer clean; headless demos OK (bass.ams 137 = missing LADSPA mvclpf24, pre-existing).
- User pushed. Crosscheck #6: clean gcc/clang rebuilds, no new warnings; only 3 JACK session deprecation warnings left per compiler (kept). Plan/Handover updated.

## After /clear (crosscheck #6 handover)
- Resumed from Handover.md. Branch 1 commit ahead of origin (9801524, crosscheck #6 docs). No CI workflows, 0 releases, 0 artifacts.
- Agreed scope done; waiting on user: push, manual GUI/listen checks, next direction.
- User: leave JACK deprecation warnings visible; commit log. Remote still at 2547e05 after reported push (9801524 not on origin).
