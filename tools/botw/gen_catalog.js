// Genera source/botw_catalog.h a partir de catalog.js (catalogo del editor original de BOTW).
// Uso:  node tools/botw/gen_catalog.js > source/botw_catalog.h
// Los nombres se pasan a ASCII (la fuente de UTools no garantiza acentos ni estrellas).
const C = require('./catalog.js');
const fold = (s) => s.normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/\u2605/g, '*').replace(/\u00b7/g, '-')
  .replace(/[\u2018\u2019]/g, "'").replace(/[\u201c\u201d]/g, '"').replace(/[^\x20-\x7e]/g, '?');
const q = (s) => '"' + fold(s).replace(/\\/g, '\\\\').replace(/"/g, '\\"') + '"';
const all = C.all();                       // items agregables del catalogo (con nombre)
const ids = new Set(all.map((d) => d.id));
// alias: ids alternativos que solo sirven para mostrar el nombre. Se leen via describe() de ids que no estan en NAMES.
const aliasIds = [];
const fs = require('fs');
const src = fs.readFileSync(__dirname + '/catalog.js', 'utf8');
const m = /const ALIASES_TXT = `([\s\S]*?)`;/.exec(src);
for (const line of m[1].split('\n')) { const id = line.split('|')[0]; if (id && !ids.has(id)) aliasIds.push(id); }
const rows = [];
for (const d of all) rows.push([d.id, d.es, d.en, 0]);
for (const id of aliasIds) { const d = C.describe(id); rows.push([id, d.es, d.en, 1]); }
let out = '// GENERADO por tools/botw/gen_catalog.js - no editar a mano.\n// Catalogo de items de BOTW (id interno, nombre ES, nombre EN). alias=1: solo para mostrar el nombre, no se puede agregar.\n';
out += '#pragma once\ntypedef struct { const char *id, *es, *en; unsigned char alias; } BCatItem;\n';
out += 'static const BCatItem BCAT[] = {\n';
for (const [id, es, en, al] of rows) out += `    {${q(id)}, ${q(es)}, ${q(en)}, ${al}},\n`;
out += '};\n#define BCAT_N ((int)(sizeof BCAT / sizeof BCAT[0]))\n';
process.stdout.write(out);
