# Credits and licences

This file lists every component the project uses, where it lives, and its licence.
The repository holds **no game data and no code from the game**. Grand Theft Auto and GTA are trademarks of
Take-Two Interactive Software.

## Original code of this repository

Everything not named below (`CMakeLists.txt`, `src/`, `config/`, `sce_sys/`, `vita/gl_probe/`, `.github/`,
`docs/`, README, this file): **MIT**, see [LICENSE](LICENSE).

## Vendored (copied into the repository)

| Path | Component | Upstream | Licence |
|---|---|---|---|
| `winrecomp/` | winrecomp runtime, templates and lifter (Copyright (c) 2026 sp00nz) | https://github.com/almost-drowned-rat/winrecomp @ `feb04ed` | MIT, see `winrecomp/LICENSE` and `winrecomp/NOTICE` |
| `winrecomp/runtime/src/media/third_party/` | dr_mp3, dr_flac, dr_wav (David Reid), stb_vorbis (Sean Barrett) | mackron/dr_libs @ `d422edf`, nothings/stb @ `003501f` | Public domain or MIT No Attribution (dr_libs); MIT or public domain (stb) |
| `winrecomp/runtime/src/overlay/third_party/stb/` | stb_truetype v1.26 (Sean Barrett / RAD Game Tools) | nothings/stb | MIT or public domain |
| `winrecomp/runtime/src/overlay/third_party/dejavu/` | DejaVu Sans Mono Bold 2.37 (Bitstream Vera, Arev glyphs) | dejavu-fonts | See `LICENSE` in that folder |
| `winrecomp/runtime/src/shaderpack/third_party/miniz/` | miniz 3.1.2 (RAD Game Tools, Valve, Rich Geldreich) | richgel999/miniz @ `77d0dce` | MIT |
| `winrecomp/runtime/src/post/third_party/librashader/librashader.h` | librashader C header (chyyran) | SnowflakePowered/librashader | MIT (header only) |
| `port/` | Android port of GTA 2 Recompiled (game-specific port layer, no game code) (Copyright (c) 2026 almost-drowned-rat) | https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android @ `26c3e11` | MIT, see `port/LICENSE` and `port/LICENSES.md` |

## Used at build time (not copied into the repository)

| Component | Where it is used | Source | Licence | Notes |
|---|---|---|---|---|
| **vitaGL** | Renderer (phase 3); CI builds it from source (`vitagl-check.yml`) | https://github.com/Rinnegatamante/vitaGL | **LGPL-3.0** (`COPYING.LESSER`) | Any VPK that links vitaGL must comply with the LGPL: give the source of vitaGL and keep it relinkable. The CI build fetches the upstream source; a release must publish the vitaGL source revision it used |
| **VitaSDK** (toolchain, `libvitashark`, `libmathneon`, stubs, `vdpm`) | CI compiler image `vitasdk/vitasdk:latest` | https://vitasdk.org | Each component under its own licence | Not shipped in the VPK; the toolchain stays in CI. Check each library's licence before shipping it |
| **math-neon** (`libmathneon.a`) | Linked by vitaGL | VitaSDK package via `vdpm` | To confirm | Licence not yet read. Must be checked before any release |
| **taihen stubs** (`-ltaihen_stub`) | Linked by vitaGL's libvitashark | VitaSDK | To confirm | Only stubs are linked; check before any release |
| **libSceShaccCgExt** | Linked by vitaGL (shader compiler extension) | VitaSDK | To confirm | Detected automatically in CI |
| **libshacccg.suprx** | Shader compiler module at run time | **the user's own Vita** | Not redistributed | Must be extracted from the user's own console; never bundled |
| **CMake, Docker, GitHub Actions** | Build infrastructure | Their own licences | Not shipped | Not part of the VPK |
| **Python lifter deps** (capstone, pefile, unshield) | CI lift step | PyPI and Debian | BSD-3-Clause, MIT, MIT | Run only in CI; not shipped |

## Game data

Not in this repository and never downloaded by it into the repository. The user supplies `GTA2.exe` from their own
copy of GTA 2 (the 2004 Rockstar freeware installer, build 2004-04-27, SHA-1 `646e1d479fa2aea12b3ff448fa23f6362f9e012f`).
CI fetches it from a secret URL that the repository owner sets, and the output is not published.

## Reviewed and deliberately not used

These projects were evaluated and **no code, files or assets from them are in this repository**:

- **gta2_re** (CriminalRETeam): no licence file. Without a licence from its authors, its code cannot be copied.
- **gta2-native** (kitbodega): contradictory licence (its LICENSE says Apache-2.0; its README says "educational / research
  purposes"). Not used unless the authors clarify.

If either project grants a licence that allows reuse, this section changes first, before any of their code is
added.
