# Changelog

## v36
- Added `CREDITS.md` / `CREDITS.es.md` with the people and projects UTools is built on, interoperates with, references or was ported from.
- **New: Extras menu** in the main panel (extensible table in `source/botw.h`) with the **BOTW save editor**: edit item quantities and durability, rupees, quick actions (max quantities, durability x2/x10/infinite), add items from the 955-item catalog, automatic backup to `sd:/wiiu/apps/Utools/BOTW_Backup/` and verified write. The engine is plain C and is tested against the original JavaScript (`tests/`).
- **Faster exFAT USB → hard drive install:** the copy step now reads from the USB and writes to the disk in parallel (reader thread + writer thread + queue of up to 6 x 2 MB blocks), raw USB reads go straight into the block buffer (no extra memory copy on 512-byte-sector drives), and the progress screen is drawn without stalling the copy. Cancel (B) and error handling are unchanged.
- Exports are always written in English regardless of the app language: `Save/<English game name>/Copy N`, English info text. Older `Copia N` copies are still recognised when importing.
- One-time cleanup on first launch: deletes the copies left by older versions (`Partidas`, `Save`), guarded by `limpieza_copias.flag` so it never runs again.
- The saves backup folder is now `sd:/wiiu/apps/Utools/Save`. An existing `Partidas` folder is renamed to `Save` automatically on start (merged if both exist).
- **New:** language switch (**ES | EN**) in the main menu panel. Changes the whole UI, including messages, tools and FTP server replies, and is saved in `sd:/wiiu/apps/Utools/idioma.txt`. Translations live in `source/lang.c`.
- Project reorganised for GitHub: `source/`, `source/fatfs/` (third party), `scripts/`, `docs/`, English and Spanish READMEs, `.gitignore`, FatFs licence file. Build output now goes to `dist/`.

## v1 – v35
See the original Spanish notes in [`docs/HISTORIAL_v1-v35.es.txt`](docs/HISTORIAL_v1-v35.es.txt). Highlights: game uninstall with save cleanup, custom icons, WUP install from SD/exFAT USB, save export/import (SaveMii-style), controller tester, file explorer with FTP client/server, disk and Internet speed tests, dark mode, touch UI.
