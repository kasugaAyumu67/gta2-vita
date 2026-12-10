# gta2-vita

Port of Grand Theft Auto 2 to PS Vita, built entirely with GitHub Actions. Widescreen is on by default (16:9 at the
Vita's native 960x544).

- Base and plan: [docs/PLAN.md](docs/PLAN.md)
- Current status: phase 0. CI builds a stub VPK (`gta2_vita.vpk`) to check the toolchain and the LiveArea.

This repo contains **no game data and no game code**. You need your own copy of GTA 2 (the 2004 Rockstar freeware
`GTA2.exe`).

## Licence

Original code: MIT, see [LICENSE](LICENSE). Every third-party component, its licence and the components that are only
used at build time are listed in [CREDITS.md](CREDITS.md).

## Credits

- [almost-drowned-rat](https://github.com/almost-drowned-rat): GTA 2 Recompiled (PC), its Android port and winrecomp (MIT).
- [vitaGL](https://github.com/Rinnegatamante/vitaGL) (LGPL-3.0), built from source in CI for the renderer.
- Full list: [CREDITS.md](CREDITS.md).
