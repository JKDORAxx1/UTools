# UTools

**Toca tu idioma · Tap your language** 👇

<details>
<summary><h3>🇪🇸 Español</h3></summary>

> Versión **v36** · [Registro de cambios](CHANGELOG.md)

UTools es un gestor de juegos para **Wii U** con **Aroma**. Con él puedes instalar y desinstalar juegos, cambiar sus iconos, copiar tus partidas, explorar archivos y probar mandos, discos e Internet.

> ⚠️ UTools modifica datos de la consola. Úsala bajo tu responsabilidad y ten siempre copias de seguridad.

## 📦 Qué necesitas

- Una Wii U con **Aroma** y **Mocha**.
- Una tarjeta SD.

## 🛠️ Compilar (Windows)

El código viene sin compilar.

1. Instala [devkitPro](https://devkitpro.org/) en `C:\devkitPro`.
2. Haz doble clic en `build.bat` (instala lo que falte y compila, con Internet).
3. Espera a que aparezca **LISTO**.

En otros sistemas: con `DEVKITPRO` definido, ejecuta `bash scripts/setup.sh` una vez y después `make`.

## 🚀 Instalar en la consola

1. Copia la carpeta `dist/wiiu` a la raíz de tu SD. Si compilaste con `make`, copia `UTools.wuhb` a `sd:/wiiu/apps/UTools/`.
2. Pon la SD en la Wii U.
3. Abre **UTools** desde el menú.

## 🎮 Controles básicos

| Para... | Haz esto |
|---|---|
| Elegir o abrir | Pulsa **A** o toca la pantalla |
| Volver o cancelar | Pulsa **B** o toca `<` |
| Desplazarte | Cruceta, stick o arrastra el dedo |
| Mostrar u ocultar el panel izquierdo | Pulsa **Y** en la pantalla principal |

La barra inferior de cada pantalla te indica qué hace cada botón.

## 🕹️ Opciones de un juego

Selecciona un juego y pulsa **A**.

### Cambiar el icono
1. Copia tu imagen (PNG, JPG, BMP o TGA) en `sd:/iconos`.
2. Elige **Cambiar icono** y selecciona la imagen. **X** actualiza la lista.
3. Si no ves el cambio en el menú de la Wii U, reinicia la consola.

Lo ideal es 128 × 128 px; otros tamaños se ajustan solos. La primera vez se guarda el icono original y puedes recuperarlo con **Restaurar icono original**.

### Desinstalar
Borra el juego, su actualización y su DLC. Antes eliges si quieres **conservar** o **borrar** tus partidas.

## 📂 Panel izquierdo

### Instalar WUP
Un WUP es una carpeta con `title.tmd`, `title.tik` y archivos `.app`.

- **Desde SD:** copia la carpeta en `sd:/install` y elige *Instalar desde SD*.
- **Desde USB exFAT:** conecta el USB y elige *Instalar desde EXFAT*. Con **X** eliges dónde instalar e **Y** vuelve a buscar.

Desde USB necesitas libre **el doble** del tamaño del juego, porque primero se hace una copia temporal.

### Exportar partidas (hacer copia)
1. Marca los juegos con **A** (**X** marca todos).
2. Pulsa **+** y elige: todo, un usuario o solo datos comunes.
3. La copia queda en `sd:/wiiu/apps/Utools/Save/`. Para cancelar, mantén **B**.

> ⚠️ La primera vez que abres la v36 se borran las copias hechas con versiones anteriores (carpetas `Partidas` y `Save`). Si tienes alguna, guárdala antes en tu PC.

### Importar partida (recuperar copia)
1. Abre el juego y guarda al menos una vez.
2. Cierra el juego.
3. Elige **Importar Partida** y selecciona la copia. Tu partida actual se respalda antes.

### Otros botones
- **Recargar juegos:** actualiza la lista.
- **Modo oscuro:** cambia los colores.
- **Idioma / Language:** cambia toda la app entre español e inglés.
- **Salir:** cierra UTools.

## 🧰 Herramientas

- **Probar mandos:** comprueba botones, sticks y táctil. Para salir, mantén **B** 2 segundos o toca *Salir*.
- **Explorador de archivos:** copia, mueve, renombra y borra archivos de la SD o de un USB exFAT, y abre imágenes y textos. Izquierda y derecha cambian de ventana.
- **FTP** (pulsa **Y** en el explorador): conéctate a un servidor, o convierte la consola en servidor para pasar archivos desde tu PC. En ese caso, escribe en tu programa FTP la dirección, el usuario `utools` y la contraseña que salen en pantalla. **B** lo detiene. Úsalo solo en tu red de casa, porque no está cifrado. Los datos de conexión que guardas quedan sin cifrar en la SD.
- **Test de disco:** mide la velocidad de lectura y escritura. **A** empieza, **Y** cambia el tamaño, **B** cancela.
- **Test de Internet:** mide latencia, descarga y subida. **A** empieza, **Y** cambia la cantidad de datos (gasta datos).

## ⭐ Extras: editor de Zelda Breath of the Wild

Edita las partidas guardadas en el disco duro o en la memoria interna.

1. Cierra el juego.
2. Entra en **Extras → Editor de BOTW** y elige la partida.
3. Cambia de pestaña (armas, comida, materiales...) con **izquierda / derecha**.
4. Haz tus cambios:
   - **A** edita el objeto seleccionado.
   - **X** agrega objetos (**Y** filtra por categoría).
   - **Y** abre acciones rápidas: rupias, máximos y durabilidad.
5. Pulsa **+** para guardar.

Antes de guardar se copia tu partida original en `sd:/wiiu/apps/Utools/BOTW_Backup/`. Los objetos clave (como la paravela) no se pueden agregar.

## 💾 SD emulada

Si usas Stroopwafel con `5upartsd.ipx`, UTools lo detecta solo. Si se equivoca, puedes elegir manualmente entre SD **emulada** o **física**.

## 👨‍💻 Para programadores

- El código está en `source/`. Las traducciones, en `source/lang.c`.
- Para agregar un Extra, añade una entrada a la tabla `EXTRAS[]` de `source/botw.h`.
- Las pruebas del editor de BOTW se ejecutan con `tests/run_botw_tests.sh` (necesita `node` y `gcc`).
- `tools/botw/` tiene el motor original en JavaScript, usado como referencia. El catálogo se genera con `node tools/botw/gen_catalog.js > source/botw_catalog.h`.

## 🙌 Créditos y agradecimientos

UTools existe gracias al trabajo de mucha gente de la escena homebrew de Wii U. Esta sección nombra a las personas y a sus proyectos.

Cubre cuatro cosas, e indica cuál aplica a cada proyecto: **base** (lo que UTools necesita para compilarse y funcionar), **interoperabilidad** (convenciones que UTools sigue o detecta), **referencias / estudiados** (proyectos citados en el código y las notas de UTools, o investigados durante el desarrollo) y **portado de** (el editor de BOTW). Los nombres y los roles salen del README o la página de créditos de cada proyecto. Si falta alguien o algo que te inspiró, añádelo aquí; y si lees esto en GitHub, abre un issue o un pull request.

> **UTools** — creado por *(escribe aquí tu nombre o alias)*.

### Base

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

### Interoperabilidad

| Proyecto | Personas | Cómo |
|---|---|---|
| [**Stroopwafel**](https://github.com/StroopwafelCFW/stroopwafel) y [**wafel_usb_partition**](https://github.com/StroopwafelCFW/wafel_usb_partition) (plugins `5usbpart.ipx` / `5upartsd.ipx`) | La organización StroopwafelCFW; los repositorios los mantiene **Jan Hofmeier** (jan-hofmeier). El [wafel_installer](https://github.com/zer00p/wafel_installer) es de **zer00p** | UTools detecta el plugin `5upartsd` para saber cuándo la SD está emulada en el disco duro y contempla el caso del USB «neutralizado» |
| [**SaveMii**](https://github.com/Ryuzaki-MrL/savemii) | Original de **Ryuzaki_MrL**; SaveMii Mod de **GabyPCgeeK**; port a WUT de **Xpl0itU**. Sus créditos agradecen a Bruno Vinicius (icono), dimok (libiosuhax, libfat), rw-r-r-0644 (lib_easy), Maschell (libmocha), Crementif y V10lator | Las copias de partidas de UTools usan la misma idea de ranuras numeradas por juego y por usuario, de modo que una copia se puede llevar a la estructura `wiiu/backups` de SaveMii (ver las notas en `docs/`) |

### Referencias / estudiados

| Proyecto | Personas | Por qué se menciona |
|---|---|---|
| [**WUP Installer GX2**](https://github.com/xhp-creations/WUP-Installer-GX2) y WUP Installer Y Mod | WUP Installer GX2 original de **Dj_Skual**; port a RPX de **xhp-creations**; basado en el Y Mod de **Yardape8000**; y en el *wupinstaller*, el Homebrew Launcher y Loadiine originales de dimok | UTools instala por MCP con la misma convención de ruta de instalación que usan WUP Installer GX2, Y Mod y NUSspli (ver los comentarios de `source/main.c`) |
| [**NUSspli**](https://github.com/V10lator/NUSspli) | **V10lator**, basado en [WUPDownloader](https://github.com/Pokes303/WUPDownloader) de **Pokes303** | Mismo flujo de instalación por MCP; referencia de cómo se comporta un instalador dentro de la consola |
| [**Wii U Transfer Tools**](https://www.dekazeta.net/foro/files/file/5771-wii-u-transfer-tools/) | Distribuido en Dekazeta (v2.0.7); la página consultada no nombra a su autor: añádelo si lo conoces | Los mensajes de error de MCP de UTools siguen los que muestran estos instaladores, y su descripción pública (transmite los juegos al USB/NAND con Mocha FSA, sin ocupar espacio en la SD) se estudió al mejorar la velocidad de la instalación desde USB exFAT. Solo se leyó la descripción pública; no se usó código ni binarios |

### Portado de

| Proyecto | Personas | Notas |
|---|---|---|
| **BOTW Save Editor** (Electron, MIT) | Su autor (el programa del que sale el editor de BOTW de *Extras*) | El editor de BOTW de **Extras** es un port a C de su motor del guardado (`save.js`, `additions.js`) y de su catálogo (`catalog.js`); los originales se conservan en [`tools/botw`](tools/botw) como referencia de pruebas |
| **savegame-editors** | **MrCheeze** (nombres extraídos por MrCheeze, según los créditos del README del BOTW Save Editor) y las listas de la comunidad que usa el catálogo del editor | Fuente de los 955 IDs y nombres de items |

### Licencias

Cada proyecto conserva su propia licencia (por ejemplo wut: zlib; FatFs: tipo BSD; Mocha: GPL-2.0; el BOTW Save Editor: MIT). Revísalas antes de redistribuir compilados. La licencia de UTools aún no se ha elegido: añade un archivo `LICENSE` antes de publicar.

*Esta lista se armó con las fuentes enlazadas arriba. No es exhaustiva: la escena de Wii U la construye mucha más gente de la que cabe aquí.*

</details>

<details>
<summary><h3>🇬🇧 English</h3></summary>

> Version **v36** · [Changelog](CHANGELOG.md)

UTools is a game manager for the **Wii U** running **Aroma**. Use it to install and uninstall games, change their icons, back up saves, browse files and test controllers, disks and Internet.

> ⚠️ UTools modifies console data. Use it at your own risk and always keep backups.

## 📦 What you need

- A Wii U with **Aroma** and **Mocha**.
- An SD card.

## 🛠️ Build (Windows)

The code is not compiled.

1. Install [devkitPro](https://devkitpro.org/) in `C:\devkitPro`.
2. Double-click `build.bat` (it installs what is missing and builds; needs Internet).
3. Wait until **DONE** appears.

Other systems: with `DEVKITPRO` set, run `bash scripts/setup.sh` once, then `make`.

## 🚀 Install on the console

1. Copy the `dist/wiiu` folder to the root of your SD card. If you built with `make`, copy `UTools.wuhb` to `sd:/wiiu/apps/UTools/`.
2. Put the SD card in the Wii U.
3. Open **UTools** from the menu.

## 🎮 Basic controls

| To... | Do this |
|---|---|
| Select or open | Press **A** or tap the screen |
| Go back or cancel | Press **B** or tap `<` |
| Scroll | D-pad, stick or drag your finger |
| Show or hide the left panel | Press **Y** on the main screen |

The bottom bar of each screen shows what each button does.

## 🕹️ Game options

Select a game and press **A**.

### Change the icon
1. Copy your image (PNG, JPG, BMP or TGA) to `sd:/iconos`.
2. Choose **Change icon** and pick the image. **X** refreshes the list.
3. If the Wii U menu doesn't show it, restart the console.

128 × 128 px is ideal; other sizes are fitted automatically. The original icon is saved the first time and you can get it back with **Restore original icon**.

### Uninstall
Removes the game, its update and its DLC. You choose first whether to **keep** or **delete** your saves.

## 📂 Left panel

### Install WUP
A WUP is a folder with `title.tmd`, `title.tik` and `.app` files.

- **From SD:** copy the folder to `sd:/install` and choose *Install from SD*.
- **From exFAT USB:** plug in the drive and choose *Install from exFAT*. **X** picks the target and **Y** rescans.

From USB you need **twice** the game size free, because a temporary copy is made first.

### Export saves (back up)
1. Mark games with **A** (**X** marks all).
2. Press **+** and choose: everything, one user or common data only.
3. The backup goes to `sd:/wiiu/apps/Utools/Save/`. Hold **B** to cancel.

> ⚠️ The first time you open v36, backups made with older versions (`Partidas` and `Save` folders) are deleted. If you have any, copy them to your PC first.

### Import save (restore)
1. Open the game and save at least once.
2. Close the game.
3. Choose **Import save** and pick the backup. Your current save is backed up first.

### Other buttons
- **Reload games:** refreshes the list.
- **Dark mode:** changes the colours.
- **Language / Idioma:** switches the whole app between Spanish and English.
- **Exit:** closes UTools.

## 🧰 Tools

- **Test controllers:** check buttons, sticks and touch. To leave, hold **B** for 2 seconds or tap *Exit*.
- **File explorer:** copy, move, rename and delete files on the SD or an exFAT USB drive, and open images and text files. Left and right switch windows.
- **FTP** (press **Y** in the explorer): connect to a server, or turn the console into a server to send files from your PC. In that case, type the address, the user `utools` and the password shown on screen into your FTP program. **B** stops it. Use it only on your home network, since it is not encrypted. Saved connection details are stored unencrypted on the SD.
- **Disk test:** measures read and write speed. **A** starts, **Y** changes size, **B** cancels.
- **Internet test:** measures latency, download and upload. **A** starts, **Y** changes the data amount (it uses data).

## ⭐ Extras: Zelda Breath of the Wild editor

Edits saves stored on the hard drive or internal memory.

1. Close the game.
2. Go to **Extras → BOTW editor** and pick the save.
3. Switch tabs (weapons, food, materials...) with **left / right**.
4. Make your changes:
   - **A** edits the selected item.
   - **X** adds items (**Y** filters by category).
   - **Y** opens quick actions: rupees, maximums and durability.
5. Press **+** to save.

Your original save is copied to `sd:/wiiu/apps/Utools/BOTW_Backup/` before saving. Key items (such as the paraglider) can't be added.

## 💾 Emulated SD

If you use Stroopwafel with `5upartsd.ipx`, UTools detects it. If it gets it wrong, you can manually choose **emulated** or **physical** SD.

## 👨‍💻 For developers

- The code is in `source/`. Translations are in `source/lang.c`.
- To add an Extra, add an entry to the `EXTRAS[]` table in `source/botw.h`.
- Run the BOTW editor tests with `tests/run_botw_tests.sh` (needs `node` and `gcc`).
- `tools/botw/` holds the original JavaScript engine, used as a reference. Generate the catalog with `node tools/botw/gen_catalog.js > source/botw_catalog.h`.

## 🙌 Credits and thanks

UTools exists thanks to the work of many people in the Wii U homebrew scene. This section names them and their projects.

It covers four things, and says which one applies to each project: **built on** (what UTools needs to build and run), **interoperates with** (conventions UTools follows or detects), **referenced / studied** (projects mentioned in UTools' code and notes, or researched while developing it), and **ported from** (the BOTW editor). Names and roles are taken from each project's own README / credits page. If someone or something that inspired you is missing, please add it here — and open an issue or pull request if you are reading this on GitHub.

> **UTools** — created by *(add your name or handle here)*.

### Built on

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

### Interoperates with

| Project | People | How |
|---|---|---|
| [**Stroopwafel**](https://github.com/StroopwafelCFW/stroopwafel) and [**wafel_usb_partition**](https://github.com/StroopwafelCFW/wafel_usb_partition) (plugins `5usbpart.ipx` / `5upartsd.ipx`) | The StroopwafelCFW organisation; the repositories are maintained by **Jan Hofmeier** (jan-hofmeier). The [wafel_installer](https://github.com/zer00p/wafel_installer) is by **zer00p** | UTools detects the `5upartsd` plugin to know when the SD card is emulated on the hard drive, and handles its "neutralized" USB case |
| [**SaveMii**](https://github.com/Ryuzaki-MrL/savemii) | Original by **Ryuzaki_MrL**; SaveMii Mod by **GabyPCgeeK**; WUT port by **Xpl0itU**. Their credits thank Bruno Vinicius (icon), dimok (libiosuhax, libfat), rw-r-r-0644 (lib_easy), Maschell (libmocha), Crementif and V10lator | UTools' save backups use the same idea of numbered slots per game and per user, so a copy can be moved to SaveMii's `wiiu/backups` structure (see the notes in `docs/`) |

### Referenced / studied

| Project | People | Why it is mentioned |
|---|---|---|
| [**WUP Installer GX2**](https://github.com/xhp-creations/WUP-Installer-GX2) and WUP Installer Y Mod | Original WUP Installer GX2 by **Dj_Skual**; RPX port by **xhp-creations**; based on the Y Mod by **Yardape8000**; and on dimok's original *wupinstaller*, Homebrew Launcher and Loadiine | UTools installs through MCP using the same install-path convention that WUP Installer GX2, Y Mod and NUSspli use (see the comments in `source/main.c`) |
| [**NUSspli**](https://github.com/V10lator/NUSspli) | **V10lator**, based on [WUPDownloader](https://github.com/Pokes303/WUPDownloader) by **Pokes303** | Same MCP install flow; reference for how an on-console installer behaves |
| [**Wii U Transfer Tools**](https://www.dekazeta.net/foro/files/file/5771-wii-u-transfer-tools/) | Distributed on Dekazeta (v2.0.7); the page consulted does not name its author — please add it if you know it | UTools' MCP error-code messages follow the ones such installers show, and its public description (streams games to the USB/NAND with Mocha FSA, no SD space needed) was studied while improving the exFAT USB install speed. Only the public description was read; no code or binaries were used |

### Ported from

| Project | People | Notes |
|---|---|---|
| **BOTW Save Editor** (Electron, MIT) | Its author (the program the *Extras* BOTW editor comes from) | The BOTW editor in **Extras** is a C port of its save engine (`save.js`, `additions.js`) and catalog (`catalog.js`); the originals are kept in [`tools/botw`](tools/botw) as the test reference |
| **savegame-editors** | **MrCheeze** (names extracted by MrCheeze, as credited in the BOTW Save Editor README) and the community lists the editor's catalog uses | Source of the 955 item IDs and names |

### Licences

Each project keeps its own licence (for example wut: zlib; FatFs: BSD-style; Mocha: GPL-2.0; the BOTW Save Editor: MIT). Check them before redistributing builds. UTools' own licence is still to be chosen — add a `LICENSE` file before publishing.

*This list was assembled from the sources linked above. It is not exhaustive: the Wii U scene is built by many more people than any page can name.*

</details>
