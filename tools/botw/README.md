# tools/botw

Material del **BOTW Save Editor** original (Electron, MIT) del que sale el editor de BOTW de UTools:

- `catalog.js`, `save.js`, `additions.js`: motor y catalogo originales en JavaScript. Sirven de **referencia** para las pruebas (`tests/run_botw_tests.sh`).
- `gen_catalog.js`: genera `source/botw_catalog.h` (tabla en C con los nombres ES/EN de los items) a partir de `catalog.js`:
  `node tools/botw/gen_catalog.js > source/botw_catalog.h`

Fuente de los IDs de items: datos del editor *savegame-editors* (nombres extraidos por MrCheeze) y listas de la comunidad, segun el README del editor original.
