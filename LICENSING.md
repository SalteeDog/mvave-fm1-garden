# Aspen Breeze licensing

Aspen Breeze is free software under the **Mozilla Public License 2.0** (`MPL-2.0`, full text in `LICENSE`), file by file.
If you change one of its files and share the result, share that file's source under the MPL.
Aspen Breeze is a continuation of **AMB-1**, created by **Charles Vestal**; Aspen Breeze is
developed by **Kieran Walsh**. It is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp)
(`base/`, a git submodule), both MPL-2.0.

AMB-1 releases through 1.2 (tags v0.9, v1.1 and v1.2) remain GPL-3.0-only. AMB-1 1.3 and later moved to
fm1-base and are MPL-2.0; Aspen Breeze, forked from AMB-1 1.3.3, is MPL-2.0. The old GPL platform code is
not in this tree.

## Where the code comes from

| What | Origin | Licence |
| --- | --- | --- |
| The platform: `base/` (boot, USB and USB audio, the TRS jack, storage, the update path, screen, panel, the screen reader, the host simulator and the browser emulator, build and install tools) | [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (@kurogedelic), Hügelton Instruments, under MPL-2.0 with his permission ([felucca-bsp#4](https://github.com/hugelton/felucca-bsp/issues/4)) | MPL-2.0 |
| `app/` (`app.c`, `app.h`, `ui.c`, `project.c`, `host.c`, `dsp/amb.c` with its Dattorro plate from FoMni-1), `web/app/`, `tests/`, `tools/` | Aspen Breeze, Kieran Walsh; from AMB-1 by Charles Vestal | MPL-2.0 |
| `app/gen/` (`env.h`, `event.c`, `event.h`, `org.c`, `org.h`, `route.c`, `route.h`, `userpiece.c`, `userpiece.h`) | Aspen Breeze, Kieran Walsh | MPL-2.0 |
| The idea of a browser emulator for FM-1 firmware (fm1-base's emulator) | [Groove OS](https://www.groove-os.com/) by Peter Gombos, whose site runs its firmware in the browser; no code from it | credit only |

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Fonts: Barlow Semi Condensed (The Barlow Project Authors), Terminus (Dimitar Toshkov Zhekov) | SIL OFL 1.1 | `base/assets/fonts/` |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package; no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments. "M-VAVE" and "FM-1" are trademarks of their
respective owners, used here only to say what hardware Aspen Breeze runs on. Aspen Breeze is independent firmware; it is not
affiliated with, endorsed by or supported by any of them.

## Radio

Aspen Breeze never enables the Bluetooth / Wi-Fi radio of the hardware.
