# Credits and acknowledgements

🌐 **English** · [Español](CREDITS.es.md)

UTools exists thanks to the work of many people in the Wii U homebrew scene. This page names them and their projects.

It covers four things, and says which one applies to each project: **built on** (what UTools needs to build and run), **interoperates with** (conventions UTools follows or detects), **referenced / studied** (projects mentioned in UTools' code and notes, or researched while developing it), and **ported from** (the BOTW editor). Names and roles are taken from each project's own README / credits page. If someone or something that inspired you is missing, please add it here — and open an issue or pull request if you are reading this on GitHub.

> **UTools** — created by *(add your name or handle here)*.

## Built on

| Project | People | What UTools uses it for |
|---|---|---|
| [**Aroma**](https://github.com/wiiu-env/Aroma) | **Maschell** and contributors. Maschell's announcement thanks, in no particular order: GaryOderNichts, quarky, rw-r-r-0644, vgmoose, exjam, Crementif, fincs, Wintermute, pwsincd, Koopa, Kinnay, jam1garner, Lazr "and many more" ([post](https://maschell.github.io/homebrew/2022/09/05/aroma.html)) | The environment UTools runs in; the `.wuhb` format and the Wii U menu launcher |
| [**Mocha**](https://github.com/dimok789/mocha) / [MochaPayload](https://github.com/wiiu-env/MochaPayload) | **dimok** (dimok789). MochaPayload credits: dimok, Maschell, orboditilt, QuarkTheAwesome. Mocha is derived from [iosuhax](https://github.com/smealum/iosuhax) (smea; its credits list smea, dimok, kanye_west, FIX94, Maschell) | Access to the MLC, the USB/WFS disk and the SD through FSA |
| **libmocha** ([wiiu-env](https://github.com/wiiu-env/libmocha)) | **Maschell** | `Mocha_MountFS`, `Mocha_UnlockFSClientEx`... used for `usb:`, `mlc:`, `sd:` and the raw exFAT access |
| [**Tiramisu**](https://gamebrew.org/wiki/Tiramisu_Wii_U) | **Maschell**; credits GaryOderNichts, Dimok, Pwsincd | The legacy environment UTools also supports |
| [**wut**](https://github.com/devkitPro/wut) | Originally the decaf-emu project, now under the **devkitPro** organisation (zlib licence). The *wut-tools* were written by WinterMute, fincs, ashquark, exjam, aliaspider, Maschell, Exzap and Crementif | The Wii U toolchain / SDK UTools is compiled with |
| [**devkitPro**](https://devkitpro.org) / devkitPPC | The devkitPro team | Compiler toolchain and package manager used by `build.bat` |
| [**SDL2 for Wii U**](https://github.com/yawut/SDL) (+ SDL2_ttf, SDL2_image) | The Wii U port is by **rw-r-r-0644, QuarkTheAwesome and exjam**, with Wii U homebrew contributors, SDL maintainers, and inspired by the libnx / libtransistor SDL2 ports. [SDL](https://libsdl.org) itself is by Sam Lantinga and the SDL contributors | All of UTools' graphics, text, touch and controller input |
| FreeType, libpng, libjpeg, zlib, bzip2 | Their respective authors | Fonts and image decoding (linked in the `Makefile`) |
| [**FatFs**](http://elm-chan.org/fsw/ff/) | **ChaN** (© 2025, BSD-style licence, see [`source/fatfs/LICENSE.txt`](source/fatfs/LICENSE.txt)) | FAT / exFAT filesystem used to read the exFAT USB drive directly |

## Interoperates with

| Project | People | How |
|---|---|---|
| [**Stroopwafel**](https://github.com/StroopwafelCFW/stroopwafel) and [**wafel_usb_partition**](https://github.com/StroopwafelCFW/wafel_usb_partition) (plugins `5usbpart.ipx` / `5upartsd.ipx`) | The StroopwafelCFW organisation; the repositories are maintained by **Jan Hofmeier** (jan-hofmeier). The [wafel_installer](https://github.com/zer00p/wafel_installer) is by **zer00p** | UTools detects the `5upartsd` plugin to know when the SD card is emulated on the hard drive, and handles its "neutralized" USB case |
| [**SaveMii**](https://github.com/Ryuzaki-MrL/savemii) | Original by **Ryuzaki_MrL**; SaveMii Mod by **GabyPCgeeK**; WUT port by **Xpl0itU**. Their credits thank Bruno Vinicius (icon), dimok (libiosuhax, libfat), rw-r-r-0644 (lib_easy), Maschell (libmocha), Crementif and V10lator | UTools' save backups use the same idea of numbered slots per game and per user, so a copy can be moved to SaveMii's `wiiu/backups` structure (see the notes in `docs/`) |

## Referenced / studied

| Project | People | Why it is mentioned |
|---|---|---|
| [**WUP Installer GX2**](https://github.com/xhp-creations/WUP-Installer-GX2) and WUP Installer Y Mod | Original WUP Installer GX2 by **Dj_Skual**; RPX port by **xhp-creations**; based on the Y Mod by **Yardape8000**; and on dimok's original *wupinstaller*, Homebrew Launcher and Loadiine | UTools installs through MCP using the same install-path convention that WUP Installer GX2, Y Mod and NUSspli use (see the comments in `source/main.c`) |
| [**NUSspli**](https://github.com/V10lator/NUSspli) | **V10lator**, based on [WUPDownloader](https://github.com/Pokes303/WUPDownloader) by **Pokes303** | Same MCP install flow; reference for how an on-console installer behaves |
| [**Wii U Transfer Tools**](https://www.dekazeta.net/foro/files/file/5771-wii-u-transfer-tools/) | Distributed on Dekazeta (v2.0.7); the page consulted does not name its author — please add it if you know it | UTools' MCP error-code messages follow the ones such installers show, and its public description (streams games to the USB/NAND with Mocha FSA, no SD space needed) was studied while improving the exFAT USB install speed. Only the public description was read; no code or binaries were used |

## Ported from

| Project | People | Notes |
|---|---|---|
| **BOTW Save Editor** (Electron, MIT) | Its author (the program the *Extras* BOTW editor comes from) | The BOTW editor in **Extras** is a C port of its save engine (`save.js`, `additions.js`) and catalog (`catalog.js`); the originals are kept in [`tools/botw`](tools/botw) as the test reference |
| **savegame-editors** | **MrCheeze** (names extracted by MrCheeze, as credited in the BOTW Save Editor README) and the community lists the editor's catalog uses | Source of the 955 item IDs and names |

## Licences

Each project keeps its own licence (for example wut: zlib; FatFs: BSD-style; Mocha: GPL-2.0; the BOTW Save Editor: MIT). Check them before redistributing builds. UTools' own licence is still to be chosen — add a `LICENSE` file before publishing.

*This list was assembled from the sources linked above. It is not exhaustive: the Wii U scene is built by many more people than any page can name.*
