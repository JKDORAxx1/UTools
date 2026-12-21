# UTools

🌐 **English** · [Español](README.es.md)

Game and WUP manager for the **Nintendo Wii U**, running under **Aroma** (with Mocha). Launch, install, uninstall and customise your games, back up saves, browse files, and run disk and network tests — all from one app, with full GamePad touch support.

> Current version: **v36** · See the [changelog](CHANGELOG.md).

## Features at a glance

| Area | What it does |
|---|---|
| **Game list** | Grid of installed games with large icons, storage badges (USB / MLC) and update/DLC badges. |
| **Change icon** | Replaces a game's icon with your own image. |
| **Uninstall** | Removes the game (and its update/DLC), optionally deleting its saves. |
| **Install WUP** | Installs from `sd:/install` or from an exFAT USB drive. |
| **Export / Import saves** | Back up and restore saves, SaveMii-compatible layout. |
| **Language** | English / Spanish switch in the main menu, remembered between runs. |
| **Extras** | Extensible menu. Includes the **BOTW save editor** (Zelda: Breath of the Wild). |
| **Tools** | Controller tester, file explorer (with FTP), disk speed test, Internet speed test. |

## Requirements

- Wii U with **Aroma** and the **Mocha** environment (Tiramisu / Stroopwafel).
- An SD card.
- To build: [devkitPro](https://devkitpro.org/) with devkitPPC, wut, SDL2, SDL2_ttf, SDL2_image and libmocha (installed automatically by the scripts).

## Installation

1. Build it (see below) or take a pre-built `UTools.wuhb`.
2. Copy `UTools.wuhb` to `sd:/wiiu/apps/UTools/`.
3. Launch it from the Aroma menu.

If you still have an older `Utools.wuhb`, delete it to avoid a duplicate entry.

## Building

**Windows** (devkitPro in `C:\devkitPro`): double-click `build.bat`.
**Other systems / manual**: with `DEVKITPRO` set, run `bash scripts/setup.sh` once and then `make`.

Output goes to `dist/wiiu/apps/UTools/` — copy the `wiiu` folder to the root of your SD card.

## Usage

### Main screen
Shows your games as a grid of large icons (the selected one grows; a game without an icon shows its initial on a colour). Press **A** on a game, or tap it, to open its options. **Y** shows or hides the left panel.

Everything can be done with the controller **or** the GamePad touch screen: tap to select, drag to scroll, tap outside a dialog to cancel, and use the `<` button in the header to go back (same as **B**). The bottom bar buttons show the matching controller button and are tappable.

### Game options (press A on a game)

- **Change icon** — Shows the size the game expects (normally 128 × 128 px) and lists the images in `sd:/iconos` (PNG, JPG, BMP or TGA). Images of a different size are scaled without distortion and centred. The original icon is backed up the first time. Press **X** to refresh the list. If the Wii U menu doesn't refresh, reboot the console.
- **Restore original icon** — Appears once a backup exists.
- **Uninstall game** — Removes the game, its update and its DLC. You choose whether to **keep** or **delete** its saves (searched in internal memory, WFS disk and SD). Runs in the background with a progress screen.
- **Cancel** — Closes the menu.

### Left panel

- **Install WUP** — Two sources:
  - *Install from SD*: WUP folders (`title.tmd`, `title.tik`, `.app` files) in `sd:/install`.
  - *Install from exFAT*: reads an exFAT USB drive directly (MBR, GPT or no partition table; 512 B and 4 KB sectors), searching up to 3 folder levels deep. The WUP is copied to `usr/tmp` of the target disk and installed through MCP, then the copy is deleted — so you need free space for **twice** the game size. Step 1 (USB → disk copy) reads and writes **at the same time** using two threads and a queue of 2 MB blocks, so it is faster than a read-then-write loop; step 2 (installation) is done by the console's own installer and its speed can't be changed by the app. **X** switches target (WFS disk / internal memory), **Y** rescans, **+** shows diagnostics, **B** cancels.
- **Export saves** — Mark one or several games (**A** or tap; **X** selects all), press **+** and choose what to export: everything, one user, or common data only. Each export creates a new `Copy N` folder in `sd:/wiiu/apps/Utools/Save/<game name in English>/` (SaveMii-style slots). Folder names and the `utools_copia.txt` text are always in English, whatever language the app is in. **On the first launch of this version, UTools deletes once the copies left by older versions (`Partidas` and `Save` folders)**; a flag file `limpieza_copias.flag` is then saved so your new exports are never deleted again (delete that flag to repeat the cleanup). Originals are never modified. Hold **B** to cancel.
- **Import save** — Restores a backup from the `Save` folder to its game on the WFS disk. The game must already have a save (open it and save once). The current save is backed up first as `<name> (n)`. Close the game before importing.
- **Reload games** — Rescans the installed games.
- **Dark mode** — Toggles the theme (remembered between runs).
- **Language / Idioma** — An **ES | EN** switch. Tap a side, or press **A** on the row to swap. The whole app changes language instantly and the choice is saved in `sd:/wiiu/apps/Utools/idioma.txt`, so it opens in that language next time. Spanish is the default.
- **Tools** — See below.
- **Extras** — A menu for additional tools (more can be added in the future; see *Adding an Extra*). It currently contains:
  - **BOTW editor** — Edits your *The Legend of Zelda: Breath of the Wild* saves found on the hard drive (or internal memory): `usr/save/00050000/<101c9400 USA | 101c9500 EUR | 10162b00 JPN>/user/<account>/<slot>/game_data.sav`. Close the game first.
    1. **Pick a save**: region, account, slot, location and date are shown.
    2. **Inventory by tabs** (Weapons, Bows, Shields, Arrows, Materials, Food, Armor, Key items): **left / right** switch tab, **A** (or tap the selected row) edits its value, **X** adds items, **Y** opens quick actions, **+** saves. Rows show the name in the app language, the internal ID, an *Equipped* / *New* badge, and `old -> new` for modified values.
    3. **Edit a value**: left / right subtract / add the step (**X** changes the step), **Y** doubles it, **A** sets the maximum (999 for quantities, *Infinite* = 9,999,999 for durability), **+** restores the original.
    4. **Quick actions**: arrows / materials / food to 999; Korok seeds and spirit orbs to maximum; durability ×2, ×10 or infinite for weapons, bows and shields; rupees (±1,000 or 999,999); discard all changes.
    5. **Add items**: pick a tab, press **X**, filter by category with **Y** and press **A**. Stackable items you already own are edited instead of duplicated, armor can't be repeated, and the game limits (20 weapons, 14 bows, 20 shields) are respected. Key items (paraglider, Sheikah Slate, champion abilities...) can't be added because they depend on quest flags. The catalog has 955 named items; food and elixirs are added without cooking data.
    6. **Save**: before writing, the original file is copied to `sd:/wiiu/apps/Utools/BOTW_Backup/` (never overwritten); then the save is written and read back to verify it. If verification fails the original is restored.
- **Exit** — Closes UTools.

### Tools

- **Test controllers** — GamePad, Pro Controller, Wii Remote, Nunchuk and Classic Controller: buttons, sticks and touch. Hold **B** for 2 s or tap *Exit* to leave.
- **File explorer** — Browse the SD and an exFAT USB drive (two windows; left/right to switch). Copy, move, rename, delete and create folders; opens images and text files. Press **Y** for **FTP**:
  - *Connect to an FTP server* (client): server, port, user and password (empty user = anonymous), saved in `sd:/wiiu/apps/Utools/ftp.cfg` in plain text. The second window becomes the remote server and works like the SD, including transfers between SD, USB and FTP.
  - *Start FTP server on the console*: shows `ftp://IP:port`, user `utools` and a random 4-digit password. **Y** toggles password, **X** toggles read-only. Root contains `sd` and `usb`. Up to 4 clients, passive and active mode. Port 21 (falls back to 2121). **B** stops it. Local network only — never expose it to the Internet. Plain FTP, no encryption.
- **Disk test (SD & HDD)** — Sequential read/write speed in MB/s using 1 MB blocks. **A** start/repeat, **Y** change size (128/256/512/1024 MB), **B** cancel. Uses a temporary file that is deleted afterwards. With an emulated SD (5upartsd) the SD and the disk are the same physical drive.
- **Internet test** — Latency (TCP connect time and jitter), download and upload speed, measured from real bytes transferred over HTTP (port 80). **A** start, **Y** data amount (10/25/50/100 MB per direction). It consumes data (up to twice the chosen size). Limited by the console's Wi-Fi (802.11n). Servers are listed at the top of `source/nettest.c`.

### Emulated SD (Stroopwafel + wafel_usb_partition)
UTools detects an emulated SD through the `5upartsd.ipx` plugin. If detection is wrong, force **emulated** or **physical** SD manually (saved in `sd:/wiiu/apps/Utools/sd_mode.txt`).

### Files created on the SD

| Path | Purpose |
|---|---|
| `sd:/wiiu/apps/Utools/` | Settings (theme, language, FTP, SD mode), name cache, `Save/` backups |
| `sd:/iconos/` | Your custom icon images |
| `sd:/install/` | WUP folders to install |

## Project layout

```
UTools/
├── source/            Application code
│   ├── main.c         UI, game list, options, installer, saves, tools
│   ├── explorer.h     File explorer
│   ├── ftp.c/.h       FTP client and server
│   ├── nettest.c/.h   Internet speed test
│   ├── vfs.c/.h       Virtual file system (sd:/, usb:/, ftp:/)
│   ├── rawfs.h        Raw USB / MBR / GPT access
│   ├── lang.c/.h      Language switch and English translations
│   ├── botw.h         Extras menu and BOTW editor screens
│   ├── botw_save.h    BOTW save engine (plain C, testable on a PC)
│   ├── botw_catalog.h BOTW item names (generated)
│   ├── logo_png.h     Embedded logo
│   └── fatfs/         FatFs (ChaN) — third party, own licence
├── tests/             Tests of the BOTW engine against the original JavaScript
├── tools/botw/        Original BOTW editor engine (reference) + catalog generator
├── meta/icon.png      App icon
├── build.bat          Single build script (Windows)
├── scripts/           Dependency setup used by build.bat
├── docs/              Historical notes (Spanish)
├── Makefile
├── README.md / README.es.md
├── CREDITS.md / CREDITS.es.md
└── CHANGELOG.md
```

## Adding an Extra

Extras live in the `EXTRAS[]` table at the top of [`source/botw.h`](source/botw.h): add an entry `{icon, "title", "description", open_function}`. `open_function` runs when the user presses **A** on it (it normally switches `st` to one of your own screens, as the BOTW editor does). Title and description are Spanish keys that go through the translation table in `source/lang.c`.

## BOTW editor tests

`tests/run_botw_tests.sh` compares the C engine (`source/botw_save.h`) with the original JavaScript engine (`tools/botw`): item list, name/category/edit rules of all 965 IDs, every operation (values, rupees, additions with all their error cases) and the exact bytes of the resulting file. Needs `node` and `gcc`.

## Translating / adding languages

The code's texts are written in Spanish. Wherever text is shown, `TR("texto")` (or the drawing functions themselves) looks it up in the table in [`source/lang.c`](source/lang.c) and returns the English version when English is selected. To fix a translation, edit its pair `{"spanish", "english"}`; to translate a new text, add a pair and keep the same `%` placeholders in the same order.

## Credits and licences

UTools stands on the work of many people. The full list — with who made what and how UTools uses or relates to it — is in **[CREDITS.md](CREDITS.md)**. In short:

- **Platform**: [Aroma](https://github.com/wiiu-env/Aroma), Mocha, libmocha and Tiramisu (Maschell, dimok and many contributors), [wut](https://github.com/devkitPro/wut) and devkitPro, the SDL2 port for Wii U (rw-r-r-0644, QuarkTheAwesome, exjam), and [FatFs](http://elm-chan.org/fsw/ff/) by ChaN ([`licence`](source/fatfs/LICENSE.txt)).
- **Interoperates with / references**: Stroopwafel and wafel_usb_partition, SaveMii, WUP Installer GX2 and Y Mod, NUSspli and Wii U Transfer Tools.
- **BOTW editor**: ported from the *BOTW Save Editor* (MIT); item names from *savegame-editors* (MrCheeze).
- A licence for UTools itself has not been chosen yet; add a `LICENSE` file before publishing if you want others to reuse the code.

## Disclaimer

UTools modifies system data (installs, uninstalls, writes icons and saves). Use it at your own risk and keep backups.
