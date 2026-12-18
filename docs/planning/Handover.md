# Handover — AMS static analysis + beginner auto-connect

Snapshot 2026-12-18, after crosscheck #7. Overwrite on each crosscheck.

## Current state
- Repo github.com/maarten-boot/alsamodular. User pushes; Claude commits locally, reads GitHub with `gh` only.
- Branch `analysis/static-check`: analysis work done (F1–F28, B1–B3, B5, M1/M2/M5–M7; see Findings.md).
  Local commit 2172b0b (Ubuntu 24.04 manual test steps in Tests.md) not pushed yet.
- Branch `feature/autoconnect` (from analysis/static-check, current): aeca5b2 code, eaac50b docs, + crosscheck #7 docs. Not pushed.
  Spec S12–S16 (Spec.md, section "Feature: beginner just play"):
  - S12 JACK outs → physical playback after activate (inputs not, mic privacy).
  - S13 ALSA seq "ams in" ← all HARDWARE MIDI sources; hot-plug via System Announce → pipe bit 8 → GUI thread rescan (`SynthData::connectMidiSources`).
  - S14a `main.cpp reexecUnderPwJack`: no JACK server + PipeWire socket + pw-jack → execvp pw-jack (guard env AMS_PWJACK). Not with -A.
  - S14b JackNoStartServer unless -J.
  - S14c no -d/-C/-P → `SynthData::initAlsaDesktop`: read/write backend (snd_pcm_writei) on pipewire/pulse/default, playback only; zita needs mmap which sound-server plugins lack. zita device with 0 ports now errors.
  - S15 starter patch `example_basic_vcf.ams` from DEMOFILEPATH, untitled (`MainWindow::loadStarterPatch`), not under NSM.
  - S16 prefs Misc tab AutoConnect / StarterPatch (in ~/.alsamodular/ams_N.cfg), `--no-autoconnect` session only; man page updated.
- Crosscheck #7: code matches S12–S16; gcc + clang clean builds no new warnings (gcc only 3 JACK session deprecations); analyzer on changed files only old main.cpp `top` report; T40–T49 PASS.

## Where work stopped
- Feature complete for agreed scope. Waiting for user: push both branches, manual T50 on Ubuntu 24.04.

## Next steps
1. User pushes `analysis/static-check` and `feature/autoconnect`.
2. User runs T50 (Tests.md) on Ubuntu 24.04 with a USB MIDI keyboard, plus earlier manual checks (T15, T18, T19, T22, T30–T32 listen, T36, T39).
3. Decide PRs: analysis/static-check → master first, then feature/autoconnect (or one PR from feature branch).
4. Optional follow-ups: regenerate .ts (`make -C src update-translations`, maintainer); title "starter" instead of "noname"; fix `--nogui` long option ('n' clashes with --nfrag); Qt6 (B4); M3, M4, M8–M12.

## Open decisions (user)
- PR order / merge to master. Follow-ups above: which, if any.

## How to build / test
- Fresh build: `autoreconf -i` in repo, then in build dir `<repo>/configure --prefix=<dir> CXXFLAGS="-O1 -g -Wall -Wextra"` (clang: add `CXX=clang++ CC=clang`), `make -j2`, `make install` (starter patch needs installed demos).
- This session's build dirs (scratchpad, may vanish on reboot): `/tmp/claude-1000/s/593574920676/scratchpad/b-gcc` (prefix `.../scratchpad/inst`, `full.log` = crosscheck #7), `.../scratchpad/b-clang` (`build.log`).
- Fake hardware MIDI keyboard: `/tmp/claude-1000/s/593574920676/scratchpad/tools/fakekbd <secs>` (source fakekbd.c next to it; sends note 60 every 0.5 s → audible if ams connected to speakers!).
- Runtime headless: `HOME=<tmp> QT_QPA_PLATFORM=offscreen timeout -k 2 5 <inst>/bin/ams -v [--no-autoconnect]`; rc 124 = ran OK. Check links: `pw-link -l`, `aconnect -l`.
- Force ALSA desktop backend: `AMS_PWJACK=1 ams` (no re-exec, JACK fails) or `ams -A`.
- Silent render test of read/write backend: ALSA_CONFIG_PATH file that includes /usr/share/alsa/alsa.conf and defines `pcm.!pipewire {type file slave.pcm "null" file "<out.raw>" format "raw"}`; null is unpaced → file grows ~130 MB/s, keep runs ≤4 s, delete after.
- Older tools (analyzer script, ASan build): see Findings.md / earlier Handover in git history (`git show 9801524:docs/planning/Handover.md`).

## Gotchas
- Host has PipeWire + pipewire-jack, no pipewire-alsa: `pipewire` pcm skipped, `pulse` used.
- Tests with auto-connect and fakekbd play through the real speakers; use --no-autoconnect for silent runs.
- First ams instance is named ams_1 (makeSynthName starts at 1) → prefs file ams_1.cfg.
- Build dir on share-local: "Clock skew detected" warning from make; harmless, but check objects rebuilt.
- Host rule: max 2 parallel build jobs. Set HOME to a temp dir when running ams.
- Starter patch not found when running from build dir without install (only a verbose warning).

## Files to read first
1. `docs/planning/Handover.md` (this)
2. `docs/planning/Spec.md` (S12–S16), `Plan.md` (19–26), `Tests.md` (T40–T50)
3. `src/synthdata.cpp` (connectJackOutputs, connectMidiSources, initAlsaDesktop, alsa_rw_thr_main), `src/main.cpp` (reexecUnderPwJack), `src/mainwindow.cpp` (prefs, loadStarterPatch)
