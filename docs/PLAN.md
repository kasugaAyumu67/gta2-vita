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

## Phase 1: done (2026-12-10)

`libgta2_port_vita.a` builds in CI (`vita-port-lib`, VitaSDK, 0 errors, 23 warnings): the port (renderer excluded)
+ the portable winrecomp runtime + the SDL3 subset + a no-op renderer. Source: `vita/CMakeLists.txt`.

What is still missing for an executable (phase 2 and 3), measured on the host with `nm -u` on the port objects:
- **Game code**: `sub_*_gen`, `gta2_recomp_lookup`, `gta2_dispatch_init` (phase 2: the lifter's C, linked into the VPK).
- **Input**: `sceCtrl` behind the SDL3 subset (no gamepads or keys yet; `wr_pad`, `wr_keys`).
- **Audio**: `sceAudioOut` behind `wr_audio_*` (not built yet: the SDL audio file).
- **Renderer**: vitaGL behind `gbh_*`, `gfx_*`, `sp_*` (the stub in `vita/render/` is a no-op).
- **Runtime**: `wr_mem.c` on Vita (guest memory bias table, from phase 1 earlier) is in the library; `wr_run` needs a Vita entry.

## Phase 1 progress (2026-12-09)

- **SDL3.** `vita/sdl3/` is a minimal SDL3 API for the Vita: 132 names the port uses, with SDL3's values.
  Host check: every `port/src/**/*.c` compiles against it with **no SDL errors**. The implementation
  (`vita/sdl3/src/sdl3_vita.c`) is not compiled yet: it needs the VitaSDK (CI).
- **Vulkan (blocker).** 17 port files fail only on `vulkan/vulkan.h`. The renderer interface
  (`port/src/render/gta2_render.h`) and `vk/wr_vk.h` use about 30 Vulkan types, and `gta2_options.c`,
  `gta2_manual.c` and `gta2_shaders.c` include Vulkan headers too. Options: (A) make those headers
  Vulkan-free under `#if defined(__vita__)` and write the vitaGL renderer behind them (a local patch to
  vendored port code, listed in VENDORED.md); (B) a stub `vulkan/vulkan.h` (hack, no clean path to the renderer).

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

## Phase 2: done (2026-12-10)

- `translate.yml` (manual only) lifts `gta2.exe` (15 C files) and `binkw32.dll` (3 C files), then links the executable against `libgta2_port_vita.a`.
- Run 48676249403 at 8579c34: lift exit 0, build exit 0, 0 compile errors, 0 unresolved symbols, VPK built (4.8 MB). The VPK is not uploaded and no artifacts are kept.
- The CI job only reports counts and symbol names. Nothing of the game leaves the runner.

Phase 3 still needs: real input (sceCtrl), audio (sceAudioOut replacing the stub), the vitaGL renderer (replacing the gbh/vid stubs), the Vita runtime entry and the `ux0:data/GTA2VITA/` data path.

### Building the VPK locally

The VPK contains the game code, so it is built on your own machine from your own copy of GTA 2:

1. Run the lifter on your installed game folder (same as CI):
   `python3 port/tools/setup_build.py lift --game <GTA2 folder> --toolkit winrecomp --config port/config --work <work dir>`
2. Build with VitaSDK installed:
   `cmake -S vita -B build -DGTA2_GEN_DIR=<work>/gen/gta2/src -DGTA2_BINK_GEN_DIR=<work>/gen/bink/src -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake && cmake --build build`
3. The VPK appears in `build/`. Copy it to the Vita yourself; do not upload it to the repo or to a release.
