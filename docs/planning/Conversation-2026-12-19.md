# Conversation 2026-12-19

- (started 2026-12-18 late) After /clear: PR #13 merged, CI on master running, no releases (artifacts API 404). User asked what M9 brings: real issue only in color files (unchecked fscanf → garbage colors, unchecked fprintf/fclose → silent bad save); rest debug prints.
- User: fix color file part only. Branch fix/color-files: readColor (3 ints 0..255, all-or-nothing load into copies), va_end, %2047s, writeColor + ferror/fclose check, warnings. S25, T62 PASS (LD_PRELOAD shim drives loadColors/saveColors headless; master shows silent 0 0 0 / partial load / no disk-full warning).
- Pushed, PR #14 open. CI green: format 50473390618, build 50473390638. T62 updated.
- PR #14 merged (master 3cb2e03) without dfb7868 (T62 CI docs, never pushed). Cherry-picked onto docs/t62-result, local fix/color-files deleted. Handover updated.
- User rule: branch fully done before push/PR ask; one push, one PR, one merge; no commits after. CI ids of a merged PR go into the next branch. Handover updated; docs/t62-result final.
- PR #15 merged (master 51a14c7), CI green. User: fix M10 → branch fix/m10-vcdelay: VCDELAY_MAX_TAP int constant (exact, 32768 even). T63 PASS: clang-tidy warning gone, 0 mismatches over 1M delay values, vcdelay_1 headless rc 124. Branch complete before push ask (rule).
- PR #16 merged (master aa96c02, CI green). User: clean ./tmp → removed 11 merged PR texts + CI draft/log. User asked what M11 brings: clang-tidy recount 66; only real issue: patch/preset combo values unchecked → switch without case, no output. User: fix → fix/combo-range: clamp in MidiControllableNames::setValRT + load warning (S27). T64 PASS via shim saveas (master keeps 99/-1). Shim renamed dialog-shim.cpp. PR #16 CI ids recorded in T63.
