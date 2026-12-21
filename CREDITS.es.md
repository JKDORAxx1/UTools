# Créditos y agradecimientos

🌐 [English](CREDITS.md) · **Español**

UTools existe gracias al trabajo de mucha gente de la escena homebrew de Wii U. Esta página nombra a las personas y a sus proyectos.

Cubre cuatro cosas, e indica cuál aplica a cada proyecto: **base** (lo que UTools necesita para compilarse y funcionar), **interoperabilidad** (convenciones que UTools sigue o detecta), **referencias / estudiados** (proyectos citados en el código y las notas de UTools, o investigados durante el desarrollo) y **portado de** (el editor de BOTW). Los nombres y los roles salen del README o la página de créditos de cada proyecto. Si falta alguien o algo que te inspiró, añádelo aquí; y si lees esto en GitHub, abre un issue o un pull request.

> **UTools** — creado por *(escribe aquí tu nombre o alias)*.

## Base

| Proyecto | Personas | Para qué lo usa UTools |
|---|---|---|
| [**Aroma**](https://github.com/wiiu-env/Aroma) | **Maschell** y colaboradores. En su anuncio, Maschell agradece (sin orden): GaryOderNichts, quarky, rw-r-r-0644, vgmoose, exjam, Crementif, fincs, Wintermute, pwsincd, Koopa, Kinnay, jam1garner, Lazr «y muchos más» ([entrada](https://maschell.github.io/homebrew/2022/09/05/aroma.html)) | El entorno donde corre UTools; el formato `.wuhb` y el lanzador del menú de la Wii U |
| [**Mocha**](https://github.com/dimok789/mocha) / [MochaPayload](https://github.com/wiiu-env/MochaPayload) | **dimok** (dimok789). Créditos de MochaPayload: dimok, Maschell, orboditilt, QuarkTheAwesome. Mocha deriva de [iosuhax](https://github.com/smealum/iosuhax) (smea; sus créditos: smea, dimok, kanye_west, FIX94, Maschell) | Acceso a la memoria interna (MLC), al disco USB/WFS y a la SD mediante FSA |
| **libmocha** ([wiiu-env](https://github.com/wiiu-env/libmocha)) | **Maschell** | `Mocha_MountFS`, `Mocha_UnlockFSClientEx`... para `usb:`, `mlc:`, `sd:` y el acceso directo al exFAT |
| [**Tiramisu**](https://gamebrew.org/wiki/Tiramisu_Wii_U) | **Maschell**; créditos: GaryOderNichts, Dimok, Pwsincd | El entorno clásico que UTools también admite |
| [**wut**](https://github.com/devkitPro/wut) | Nació en el proyecto decaf-emu y hoy está en la organización **devkitPro** (licencia zlib). Las *wut-tools* las escribieron WinterMute, fincs, ashquark, exjam, aliaspider, Maschell, Exzap y Crementif | La cadena de herramientas / SDK de Wii U con la que se compila UTools |
| [**devkitPro**](https://devkitpro.org) / devkitPPC | El equipo de devkitPro | Compilador y gestor de paquetes que usa `build.bat` |
| [**SDL2 para Wii U**](https://github.com/yawut/SDL) (+ SDL2_ttf, SDL2_image) | El port a Wii U es de **rw-r-r-0644, QuarkTheAwesome y exjam**, con colaboradores del homebrew de Wii U y los mantenedores de SDL, e inspirado en los ports de SDL2 de libnx / libtransistor. [SDL](https://libsdl.org) es de Sam Lantinga y los colaboradores de SDL | Todos los gráficos, el texto, el táctil y los mandos de UTools |
| FreeType, libpng, libjpeg, zlib, bzip2 | Sus respectivos autores | Fuentes y decodificación de imágenes (enlazadas en el `Makefile`) |
| [**FatFs**](http://elm-chan.org/fsw/ff/) | **ChaN** (© 2025, licencia tipo BSD, ver [`source/fatfs/LICENSE.txt`](source/fatfs/LICENSE.txt)) | Sistema de archivos FAT / exFAT con el que se lee directamente el USB exFAT |

## Interoperabilidad

| Proyecto | Personas | Cómo |
|---|---|---|
| [**Stroopwafel**](https://github.com/StroopwafelCFW/stroopwafel) y [**wafel_usb_partition**](https://github.com/StroopwafelCFW/wafel_usb_partition) (plugins `5usbpart.ipx` / `5upartsd.ipx`) | La organización StroopwafelCFW; los repositorios los mantiene **Jan Hofmeier** (jan-hofmeier). El [wafel_installer](https://github.com/zer00p/wafel_installer) es de **zer00p** | UTools detecta el plugin `5upartsd` para saber cuándo la SD está emulada en el disco duro y contempla el caso del USB «neutralizado» |
| [**SaveMii**](https://github.com/Ryuzaki-MrL/savemii) | Original de **Ryuzaki_MrL**; SaveMii Mod de **GabyPCgeeK**; port a WUT de **Xpl0itU**. Sus créditos agradecen a Bruno Vinicius (icono), dimok (libiosuhax, libfat), rw-r-r-0644 (lib_easy), Maschell (libmocha), Crementif y V10lator | Las copias de partidas de UTools usan la misma idea de ranuras numeradas por juego y por usuario, de modo que una copia se puede llevar a la estructura `wiiu/backups` de SaveMii (ver las notas en `docs/`) |

## Referencias / estudiados

| Proyecto | Personas | Por qué se menciona |
|---|---|---|
| [**WUP Installer GX2**](https://github.com/xhp-creations/WUP-Installer-GX2) y WUP Installer Y Mod | WUP Installer GX2 original de **Dj_Skual**; port a RPX de **xhp-creations**; basado en el Y Mod de **Yardape8000**; y en el *wupinstaller*, el Homebrew Launcher y Loadiine originales de dimok | UTools instala por MCP con la misma convención de ruta de instalación que usan WUP Installer GX2, Y Mod y NUSspli (ver los comentarios de `source/main.c`) |
| [**NUSspli**](https://github.com/V10lator/NUSspli) | **V10lator**, basado en [WUPDownloader](https://github.com/Pokes303/WUPDownloader) de **Pokes303** | Mismo flujo de instalación por MCP; referencia de cómo se comporta un instalador dentro de la consola |
| [**Wii U Transfer Tools**](https://www.dekazeta.net/foro/files/file/5771-wii-u-transfer-tools/) | Distribuido en Dekazeta (v2.0.7); la página consultada no nombra a su autor: añádelo si lo conoces | Los mensajes de error de MCP de UTools siguen los que muestran estos instaladores, y su descripción pública (transmite los juegos al USB/NAND con Mocha FSA, sin ocupar espacio en la SD) se estudió al mejorar la velocidad de la instalación desde USB exFAT. Solo se leyó la descripción pública; no se usó código ni binarios |

## Portado de

| Proyecto | Personas | Notas |
|---|---|---|
| **BOTW Save Editor** (Electron, MIT) | Su autor (el programa del que sale el editor de BOTW de *Extras*) | El editor de BOTW de **Extras** es un port a C de su motor del guardado (`save.js`, `additions.js`) y de su catálogo (`catalog.js`); los originales se conservan en [`tools/botw`](tools/botw) como referencia de pruebas |
| **savegame-editors** | **MrCheeze** (nombres extraídos por MrCheeze, según los créditos del README del BOTW Save Editor) y las listas de la comunidad que usa el catálogo del editor | Fuente de los 955 IDs y nombres de items |

## Licencias

Cada proyecto conserva su propia licencia (por ejemplo wut: zlib; FatFs: tipo BSD; Mocha: GPL-2.0; el BOTW Save Editor: MIT). Revísalas antes de redistribuir compilados. La licencia de UTools aún no se ha elegido: añade un archivo `LICENSE` antes de publicar.

*Esta lista se armó con las fuentes enlazadas arriba. No es exhaustiva: la escena de Wii U la construye mucha más gente de la que cabe en una página.*
