# UTools

🌐 [English](README.md) · **Español**

Gestor de juegos y WUP para **Nintendo Wii U**, bajo **Aroma** (con Mocha). Abre, instala, desinstala y personaliza tus juegos, respalda partidas, explora archivos y haz pruebas de disco y de red, todo desde una sola aplicación con soporte táctil completo del GamePad.

> Versión actual: **v36** · Consulta el [registro de cambios](CHANGELOG.md).

## Resumen de funciones

| Área | Qué hace |
|---|---|
| **Lista de juegos** | Cuadrícula con iconos grandes, etiquetas de almacenamiento (USB / MLC) e insignia de actualización/DLC. |
| **Cambiar icono** | Sustituye el icono de un juego por una imagen tuya. |
| **Desinstalar** | Quita el juego (y su update/DLC), con opción de borrar sus partidas. |
| **Instalar WUP** | Instala desde `sd:/install` o desde un USB exFAT. |
| **Exportar / Importar partidas** | Copias de seguridad y restauración, con estructura compatible con SaveMii. |
| **Idioma** | Interruptor Español / English en el menú principal, se recuerda al reabrir. |
| **Extras** | Menú ampliable. Incluye el **editor de partidas de BOTW** (Zelda: Breath of the Wild). |
| **Herramientas** | Probar mandos, explorador de archivos (con FTP), test de disco y test de Internet. |

## Requisitos

- Wii U con **Aroma** y el entorno **Mocha** (Tiramisu / Stroopwafel).
- Tarjeta SD.
- Para compilar: [devkitPro](https://devkitpro.org/) con devkitPPC, wut, SDL2, SDL2_ttf, SDL2_image y libmocha (los scripts los instalan solos).

## Instalación

1. Compílala (ver abajo) o usa un `UTools.wuhb` ya compilado.
2. Copia `UTools.wuhb` a `sd:/wiiu/apps/UTools/`.
3. Ábrela desde el menú de Aroma.

Si conservas un `Utools.wuhb` antiguo, bórralo para no verlo duplicado.

## Compilación

**Windows** (devkitPro en `C:\devkitPro`): haz doble clic en `build.bat`.
**Otros sistemas / manual**: con `DEVKITPRO` definido, ejecuta `bash scripts/setup.sh` una vez y luego `make`.

El resultado queda en `dist/wiiu/apps/UTools/`; copia la carpeta `wiiu` a la raíz de la SD.

## Uso

### Pantalla principal
Muestra tus juegos en una cuadrícula de iconos grandes (el seleccionado crece; si un juego no tiene icono se muestra su inicial sobre un color). Pulsa **A** sobre un juego, o tócalo, para abrir sus opciones. **Y** muestra u oculta el panel izquierdo.

Todo se puede manejar con el mando **o** con la pantalla táctil del GamePad: toca para seleccionar, arrastra para desplazarte, toca fuera de un cuadro de diálogo para cancelar y usa el botón `<` de la cabecera para volver (equivale a **B**). Los botones de la barra inferior muestran la letra del botón equivalente y se pueden tocar.

### Opciones del juego (A sobre un juego)

- **Cambiar icono** — Indica el tamaño que pide el juego (normalmente 128 × 128 px) y lista las imágenes de `sd:/iconos` (PNG, JPG, BMP o TGA). Las de otro tamaño se reescalan sin deformar y se centran. La primera vez se guarda una copia del icono original. **X** actualiza la lista. Si el menú de la Wii U no lo refresca, reinicia la consola.
- **Restaurar icono original** — Aparece cuando existe la copia de respaldo.
- **Desinstalar juego** — Quita el juego, su actualización y su DLC. Eliges si **conservar** o **borrar** las partidas (se buscan en memoria interna, disco WFS y SD). Se ejecuta en segundo plano con una pantalla de progreso.
- **Cancelar** — Cierra el menú.

### Panel izquierdo

- **Instalar WUP** — Dos orígenes:
  - *Instalar desde SD*: carpetas WUP (`title.tmd`, `title.tik` y archivos `.app`) en `sd:/install`.
  - *Instalar desde EXFAT*: lee directamente un USB exFAT (MBR, GPT o sin particiones; sectores de 512 B y 4 KB) y busca hasta 3 niveles de carpetas. El WUP se copia a `usr/tmp` del disco de destino y se instala con MCP; después se borra la copia, así que hace falta espacio libre para **el doble** del tamaño del juego. El paso 1 (copia USB → disco) **lee y escribe a la vez** con dos hilos y una cola de bloques de 2 MB, por lo que es más rápido que un bucle de leer y luego escribir; el paso 2 (instalación) lo hace el instalador de la propia consola y la app no puede cambiar su velocidad. **X** cambia el destino (disco WFS / memoria interna), **Y** vuelve a buscar, **+** muestra el diagnóstico y **B** cancela.
- **Exportar Partidas** — Marca uno o varios juegos (**A** o tocando; **X** todos), pulsa **+** y elige qué exportar: todo, un usuario o solo datos comunes. Cada exportación crea una carpeta `Copy N` nueva en `sd:/wiiu/apps/Utools/Save/<nombre del juego en inglés>/` (ranuras al estilo SaveMii). Los nombres de carpeta y el texto del archivo `utools_copia.txt` están siempre en inglés, sea cual sea el idioma de la app. **Al abrir esta versión por primera vez, UTools borra una sola vez las copias que dejaron versiones anteriores (carpetas `Partidas` y `Save`)**; después guarda la marca `limpieza_copias.flag` para que tus exportaciones nuevas no se borren nunca más (borra esa marca para repetir la limpieza). Las originales no se modifican. Mantén **B** para cancelar.
- **Importar Partida** — Devuelve una copia de la carpeta `Save` a su juego en el disco WFS. El juego debe tener ya una partida (ábrelo y guarda una vez). Antes de escribir se respalda la partida actual como `<nombre> (n)`. Cierra el juego antes de importar.
- **Recargar juegos** — Vuelve a leer los juegos instalados.
- **Modo oscuro** — Cambia el tema (se recuerda al abrir).
- **Idioma / Language** — Un interruptor **ES | EN**. Toca un lado, o pulsa **A** sobre la fila para alternar. Toda la aplicación cambia de idioma al instante y la elección se guarda en `sd:/wiiu/apps/Utools/idioma.txt`, así que se abre en ese idioma la próxima vez. Por defecto está en español.
- **Herramientas** — Ver abajo.
- **Extras** — Menú para herramientas adicionales (se pueden agregar más en el futuro; ver *Agregar un Extra*). Ahora contiene:
  - **Editor de BOTW** — Edita tus partidas de *The Legend of Zelda: Breath of the Wild* que están en el disco duro (o en la memoria interna): `usr/save/00050000/<101c9400 USA | 101c9500 EUR | 10162b00 JPN>/user/<cuenta>/<ranura>/game_data.sav`. Cierra el juego antes.
    1. **Elige la partida**: se muestran región, cuenta, ranura, ubicación y fecha.
    2. **Inventario por pestañas** (Armas, Arcos, Escudos, Flechas, Materiales, Comida, Armaduras, Objetos clave): **izquierda / derecha** cambian de pestaña, **A** (o tocar la fila seleccionada) edita su valor, **X** agrega items, **Y** abre las acciones rápidas, **+** guarda. Cada fila muestra el nombre en el idioma de la app, el ID interno, la insignia *Equipado* / *Nuevo* y `antes -> ahora` si el valor cambió.
    3. **Editar un valor**: izquierda / derecha restan / suman el paso (**X** cambia el paso), **Y** lo duplica, **A** pone el máximo (999 en cantidades, *Infinita* = 9.999.999 en durabilidad), **+** restaura el original.
    4. **Acciones rápidas**: flechas / materiales / comida a 999; semillas kolog y orbes al máximo; durabilidad ×2, ×10 o infinita en armas, arcos y escudos; rupias (±1.000 o 999.999); descartar todos los cambios.
    5. **Agregar items**: elige una pestaña, pulsa **X**, filtra por categoría con **Y** y pulsa **A**. Los apilables que ya tienes se editan en lugar de duplicarse, las armaduras no se repiten y se respetan los límites del juego (20 armas, 14 arcos, 20 escudos). Los objetos clave (paravela, Piedra Sheikah, habilidades de campeones...) no se pueden agregar porque dependen de banderas de misión. El catálogo tiene 955 items con nombre; los platos y elixires se agregan sin datos de cocina.
    6. **Guardar**: antes de escribir, el archivo original se copia a `sd:/wiiu/apps/Utools/BOTW_Backup/` (nunca se pisa una copia anterior); después se escribe la partida y se vuelve a leer para verificarla. Si la verificación falla, se restaura el original.
- **Salir** — Cierra UTools.

### Herramientas

- **Probar mandos** — GamePad, Mando Pro, Wii Remote, Nunchuk y Mando Clásico: botones, sticks y pantalla táctil. Para salir, mantén **B** 2 segundos o toca *Salir*.
- **Explorador de archivos** — Explora la SD y un USB exFAT (dos ventanas; izquierda/derecha para cambiar). Copiar, mover, renombrar, borrar y crear carpetas; abre imágenes y textos. Con **Y** accedes a **FTP**:
  - *Conectar a un servidor FTP* (cliente): servidor, puerto, usuario y contraseña (usuario vacío = anonymous), guardados en texto plano en `sd:/wiiu/apps/Utools/ftp.cfg`. La segunda ventana pasa a ser el servidor remoto y funciona igual que la SD, incluso entre SD, USB y FTP.
  - *Iniciar servidor FTP en la consola*: muestra `ftp://IP:puerto`, usuario `utools` y una contraseña aleatoria de 4 cifras. **Y** activa/desactiva la contraseña y **X** el modo solo lectura. La raíz contiene `sd` y `usb`. Hasta 4 clientes, modo pasivo y activo. Puerto 21 (si no puede, 2121). **B** lo detiene. Solo para red local: no abras el puerto en el router. FTP normal, sin cifrado.
- **Test de disco (SD y HDD)** — Velocidad secuencial de lectura y escritura en MB/s con bloques de 1 MB. **A** inicia/repite, **Y** cambia el tamaño (128/256/512/1024 MB), **B** cancela. Usa un archivo temporal que se borra al terminar. Con SD emulada (5upartsd) la SD y el disco son la misma unidad física.
- **Test de Internet** — Latencia (tiempo de conexión TCP y jitter), velocidad de descarga y de subida, medidas con bytes reales por HTTP (puerto 80). **A** inicia, **Y** cambia la cantidad de datos (10/25/50/100 MB por sentido). Gasta datos (hasta el doble del tamaño elegido) y está limitado por el Wi-Fi de la consola (802.11n). Los servidores están en la tabla al inicio de `source/nettest.c`.

### SD emulada (Stroopwafel + wafel_usb_partition)
UTools detecta la SD emulada por el plugin `5upartsd.ipx`. Si la detección falla, puedes forzar SD **emulada** o **física** (se guarda en `sd:/wiiu/apps/Utools/sd_mode.txt`).

### Archivos que crea en la SD

| Ruta | Para qué |
|---|---|
| `sd:/wiiu/apps/Utools/` | Ajustes (tema, idioma, FTP, modo SD), caché de nombres, copias en `Save/` |
| `sd:/iconos/` | Tus imágenes de iconos personalizados |
| `sd:/install/` | Carpetas WUP a instalar |

## Estructura del proyecto

```
UTools/
├── source/            Código de la aplicación
│   ├── main.c         Interfaz, lista de juegos, opciones, instalador, partidas, herramientas
│   ├── explorer.h     Explorador de archivos
│   ├── ftp.c/.h       Cliente y servidor FTP
│   ├── nettest.c/.h   Test de Internet
│   ├── vfs.c/.h       Sistema de archivos virtual (sd:/, usb:/, ftp:/)
│   ├── rawfs.h        Acceso raw a USB / MBR / GPT
│   ├── lang.c/.h      Cambio de idioma y traducciones al inglés
│   ├── botw.h         Menú Extras y pantallas del editor de BOTW
│   ├── botw_save.h    Motor del guardado de BOTW (C puro, se prueba en un PC)
│   ├── botw_catalog.h Nombres de items de BOTW (generado)
│   ├── logo_png.h     Logo incrustado
│   └── fatfs/         FatFs (ChaN): de terceros, con su propia licencia
├── tests/             Pruebas del motor de BOTW contra el JavaScript original
├── tools/botw/        Motor original del editor de BOTW (referencia) + generador del catálogo
├── meta/icon.png      Icono de la app
├── build.bat          Único script de compilación (Windows)
├── scripts/           Instalación de dependencias (la usa build.bat)
├── docs/              Notas históricas (español)
├── Makefile
├── README.md / README.es.md
├── CREDITS.md / CREDITS.es.md
└── CHANGELOG.md
```

## Agregar un Extra

Los Extras están en la tabla `EXTRAS[]` al inicio de [`source/botw.h`](source/botw.h): agrega una entrada `{icono, "título", "descripción", función_abrir}`. `función_abrir` se ejecuta cuando el usuario pulsa **A** sobre ella (normalmente cambia `st` a una pantalla propia, como hace el editor de BOTW). El título y la descripción son claves en español que pasan por la tabla de traducciones de `source/lang.c`.

## Pruebas del editor de BOTW

`tests/run_botw_tests.sh` compara el motor en C (`source/botw_save.h`) con el motor original en JavaScript (`tools/botw`): lista de items, reglas de nombre/categoría/edición de los 965 IDs, cada operación (valores, rupias, altas con todos sus casos de error) y los bytes exactos del archivo resultante. Necesita `node` y `gcc`.

## Traducir / añadir idiomas

Los textos del código están en español. Donde se muestra texto, `TR("texto")` (o las propias funciones de dibujo) lo busca en la tabla de [`source/lang.c`](source/lang.c) y devuelve la versión en inglés cuando está seleccionado. Para corregir una traducción, edita su pareja `{"español", "inglés"}`; para traducir un texto nuevo, añade una pareja manteniendo los mismos `%` en el mismo orden.

## Créditos y licencias

UTools se apoya en el trabajo de mucha gente. La lista completa —quién hizo qué y cómo UTools lo usa o se relaciona con ello— está en **[CREDITS.es.md](CREDITS.es.md)**. En resumen:

- **Plataforma**: [Aroma](https://github.com/wiiu-env/Aroma), Mocha, libmocha y Tiramisu (Maschell, dimok y muchos colaboradores), [wut](https://github.com/devkitPro/wut) y devkitPro, el port de SDL2 para Wii U (rw-r-r-0644, QuarkTheAwesome, exjam) y [FatFs](http://elm-chan.org/fsw/ff/) de ChaN ([`licencia`](source/fatfs/LICENSE.txt)).
- **Interoperabilidad / referencias**: Stroopwafel y wafel_usb_partition, SaveMii, WUP Installer GX2 y Y Mod, NUSspli y Wii U Transfer Tools.
- **Editor de BOTW**: portado del *BOTW Save Editor* (MIT); nombres de items de *savegame-editors* (MrCheeze).
- Aún no se ha elegido una licencia para UTools; añade un archivo `LICENSE` antes de publicar si quieres que otros reutilicen el código.

## Aviso

UTools modifica datos del sistema (instala, desinstala, escribe iconos y partidas). Úsala bajo tu responsabilidad y mantén copias de seguridad.
