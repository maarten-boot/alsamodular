# Conversation 2026-12-17

- User: fix F22–F25, F26 later; commit when sanitizer run clean. First F22 fix failed to compile (protected ~Module; rc printing bug hid it) → delete via ~QWidget. Second issue: ~MainWindow clearConfig empties listModule → delete all Module children.
- New F27 (vocoder channel map UB/overflow) found after F24 fix; fixed. New F28 (v8seq aux index −8); user: hold last aux values.
- Full ASan/UBSan run: only F26 left. Committed 9bffbf3.
