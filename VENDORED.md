# Vendored sources

Snapshots, not submodules (phase 1). Update by re-copying and bumping these hashes.

| Directory | Upstream | Commit |
|---|---|---|
| `port/` | https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android | `26c3e11ea99500796743435064c1533aaf0fc045` |
| `winrecomp/` (runtime, templates) | https://github.com/almost-drowned-rat/winrecomp | `feb04ed0eef603dc81f15892e45fc2bab134a651` |

Licences: `port/LICENSE` and `winrecomp/LICENSE` (MIT). See `port/LICENSES.md`.

## Local patches (Vita, phase 1)

All under `#if defined(__vita__)` or `#if !defined(__vita__)`; the desktop/Android builds are unchanged.

| File | Change |
|---|---|
| `port/src/render/gta2_render.h` | Vulkan handle types become opaque pointers on Vita (no `vk/wr_vk.h`) |
| `port/src/gta2_options.c` | No `vk/wr_vk.h` on Vita; the `WR_PERF_*` enum is repeated |
| `port/src/gta2_manual.c` | No `vk/wr_vk.h` on Vita |
| `port/src/gta2_shaders.c` | No `post/shader_pass.h` on Vita; the three `sp_*` prototypes it uses |
| `port/src/gta2_radar.c` | `wr_vk_texture` is an opaque typedef on Vita |
| `port/src/gta2_options.c`, `gta2_manual.c` | Vita branch includes `vita/include/wr_vk_vita.h` (the overlay API) |
| `winrecomp/runtime/src/win32/kernel32.c` | `now_filetime` uses `time()` on Vita (the Vita libc has no `timespec_get`) |

Vita-only sources of the runtime and the port (not in the desktop build): `vita/sdl3/` (SDL3 subset),
`vita/render/vita_render_stub.c` (no-op renderer and performance-overlay text), `vita/include/` (miniz export, overlay API).

Not compiled on Vita (phase 3, the vitaGL renderer replaces them): `port/src/render/bloom.c`, `gbh.c`, `vid.c`.
Host check (`gcc -fsyntax-only -D__vita__` with `vita/sdl3/include`): every other `port/src/**/*.c` passes.
