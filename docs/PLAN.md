# GTA 2 on PS Vita - plan

## Licence review (2026-12-09)

The base stays winrecomp + the almost-drowned-rat port, both MIT. The gta2-native + gta2_re route was dropped:
gta2_re has no licence file, and gta2-native contradicts itself (Apache-2.0 LICENSE vs. "educational" README).
Neither project's code is in the repository. Details and the list of build-time components are in
[CREDITS.md](../CREDITS.md). Before any release: check the licences of math-neon, taihen and libSceShaccCgExt, and
publish the vitaGL source revision used (LGPL-3.0).

## Base (decided 2026-12-08)

| Piece | Source | Why |
|---|---|---|
| Game port | [Grand-Theft-Auto-2-Recompiled-Android](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android) (MIT) | Already ARM64 and free of Windows/x86 host code; has a `GTA2_PORT_ONLY` build that yields the port + runtime as a static library, without game code |
| Recompiler / runtime | [winrecomp](https://github.com/almost-drowned-rat/winrecomp) (MIT) | Lifts `GTA2.exe` (x86 PE) to C ahead of time: `tools/lift.sh` |
| Reference | [Grand-Theft-Auto-2-Recompiled](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled) (PC, MIT) | Source of truth for the port; widescreen options 4:3 / 16:9 / 16:10 / 21:9 |

Not chosen: the PS1 recomp by alexbeavs-ps1-ports (another platform and disc data).

Key difference from the Android port: Android translates and compiles **on the device**. A Vita can't compile
at run time, so the translation runs in CI (`GTA2.exe` comes from a secret URL, never from the repo), and the
VPK ships the generated C already compiled.

## Blockers

1. **Renderer.** winrecomp only has a Vulkan backend (`runtime/src/vk`). Vita needs a vitaGL backend (GL ES 2 style).
2. **Input/audio.** SDL3 doesn't run on Vita. Use `sceCtrl` for input and `sceAudioOut` for audio.
3. **Architecture.** Vita is 32-bit ARMv7 (Cortex-A9, 333 MHz, 512 MB). The guest flat memory must fit the 32-bit
   host, using the checked memory path (see the Wario Vita notes for the same issue).
4. **Size.** The lifted GTA 2 is about 1.1M lines of C. Compile it with `-O2` in CI and check the build time.

## Phases

- **Phase 0 (this branch).** Stub VPK built in GitHub Actions (`vitasdk/vitasdk`), with the LiveArea and
  `config/defaults.ini` (widescreen on by default: 16:9 at 960x544).
- **Phase 1.** Import the port source (`GTA2_PORT_ONLY`) and winrecomp runtime without the renderer. Build in CI
  and get the link to pass.
- **Phase 2.** Translate `GTA2.exe` in CI from a secret URL (same pattern as `WARIO_DATA_URL`), lift with
  `tools/lift.sh`, and link the generated code into the VPK.
- **Phase 3.** vitaGL renderer, `sceCtrl` input, `sceAudioOut` audio.
- **Phase 4.** Game data on the Vita (`ux0:data/GTA2VITA/`), first run, and tests on hardware.

Game data is not in the repo. The user supplies `GTA2.exe` (the free 2004 installer).
