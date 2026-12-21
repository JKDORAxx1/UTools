// Referencia en JavaScript (motor original) para comparar con el motor en C (source/botw_save.h).
// Uso: node tests/botw_engine_ref.js <dir_salida>     genera synth.sav, ops.txt y los resultados esperados
const fs = require('fs'), path = require('path');
const O = path.join(__dirname, '..', 'tools', 'botw');   // motor original en JavaScript (copia en tools/botw)
const { BotwSave, crc32, SLOT_COUNT } = require(O + '/save');
const C = require(O + '/catalog');
const { applyAdditions } = require(O + '/additions');
const out = process.argv[2] || '.'; fs.mkdirSync(out, { recursive: true });
const fold = (s) => s.normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/\u2605/g, '*').replace(/\u00b7/g, '-')
  .replace(/[\u2018\u2019]/g, "'").replace(/[\u201c\u201d]/g, '"').replace(/[^\x20-\x7e]/g, '?');

function buildSave(items) {
  const pairs = []; const push = (name, v = 0) => pairs.push([crc32(name), v >>> 0]);
  for (let i = 0; i < 40; i++) push('Filler_' + i, i);
  push('CurrentRupee', 1234); push('MaxHartValue', 12);
  for (let s = 0; s < SLOT_COUNT; s++) { const nb = Buffer.alloc(64); if (items[s]) nb.write(items[s].id, 0, 'latin1'); for (let k = 0; k < 16; k++) push('PorchItem', nb.readUInt32BE(k * 4)); }
  for (let s = 0; s < SLOT_COUNT; s++) push('PorchItem_EquipFlag', items[s] && items[s].eq ? 1 : 0);
  for (let s = 0; s < SLOT_COUNT; s++) push('PorchItem_Value1', items[s] ? items[s].v : 0);
  for (let s = 0; s < SLOT_COUNT; s++) push('PorchItem_Value2', items[s] ? (items[s].x || 0) : 0);
  for (let i = 0; i < 80; i++) push('Tail_' + i, i);
  const b = Buffer.alloc(4 + pairs.length * 8); b.writeUInt32BE(0x471e, 0);
  pairs.forEach(([h, v], i) => { b.writeUInt32BE(h, 4 + i * 8); b.writeUInt32BE(v, 8 + i * 8); });
  return b;
}
const items = [
  { id: 'Weapon_Sword_001', v: 1500, eq: true, x: 7 }, { id: 'Weapon_Bow_001', v: 800 }, { id: 'Armor_001_Head', v: 1, x: 3 },
  { id: 'NormalArrow', v: 50 }, { id: 'Item_Fruit_A', v: 3 }, { id: 'Weapon_Sword_999', v: 40 }, { id: 'Item_Fruit_Z99', v: 2 },
  { id: 'Armor_999_Upper', v: 1 }, { id: 'Obj_KorokNuts', v: 12 }, { id: 'Item_Cook_C_17', v: 4 }, { id: 'Item_Cook_A_01', v: 2 },
  { id: 'Obj_DungeonClearSeal', v: 5 }, { id: 'Obj_HeartUtuwa_00', v: 1 }, { id: 'SomeKeyThing', v: 1 }, { id: 'Animal_Insect_A', v: 9 },
];
// 15 espadas mas (17 en total): se pueden agregar 3 mas hasta el limite de 20
for (let i = 0; i < 15; i++) items.push({ id: 'Weapon_Sword_0' + String(10 + i), v: 100 + i });
fs.writeFileSync(path.join(out, 'synth.sav'), buildSave(items));

// ----- operaciones (mismo formato que lee el test en C)
const ops = [
  'set 0 99999', 'set 3 999', 'set 1000 5', 'rupees 999999', 'rupees 1000000',
  'add NormalArrow 10', 'add Weapon_Sword_070 9999999', 'add Weapon_Bow_015 9999999', 'add Armor_002_Head 1', 'add Armor_001_Head 1',
  'add Item_Mushroom_A 999', 'add Item_Mushroom_A 5', 'add Item_Mushroom_B 0', 'add Item_Mushroom_B 1000', 'add Nope_Item 1',
  'add Weapon_Sword_999 1', 'add Obj_KorokNuts 900', 'add Obj_DungeonClearSeal 100', 'add Weapon_Shield_001 9999999',
  'add Weapon_Sword_071 9999999', 'add Weapon_Sword_072 9999999', 'add Weapon_Sword_073 9999999', 'add Weapon_Sword_056 9999999',
];
fs.writeFileSync(path.join(out, 'ops.txt'), ops.join('\n') + '\n');
const s = new BotwSave(fs.readFileSync(path.join(out, 'synth.sav')));
const lines = [];
const itemsDump = () => s.getItems().map((i) => `${i.slot}\t${i.id}\t${i.value}\t${i.equipped ? 1 : 0}`).join('\n');
fs.writeFileSync(path.join(out, 'items0.tsv'), itemsDump() + '\n');
const code = (m) => /desconocido/.test(m) ? -1 : /clave/.test(m) ? -2 : /inválida/.test(m) ? -3 : /edita su cantidad/.test(m) ? -4 : /ya está en el inventario/.test(m) ? -5 : /límite/.test(m) ? -6 : /lleno/.test(m) ? -7 : -99;
for (const l of ops) {
  const [t, a, b] = l.split(' ');
  if (t === 'set') { try { s.setValue(+a, +b); lines.push(l + ' -> ok'); } catch (e) { lines.push(l + ' -> err'); } }
  else if (t === 'rupees') { try { s.rupees = +a; lines.push(l + ' -> ok'); } catch (e) { lines.push(l + ' -> err'); } }
  else { try { const before = s.nextFreeSlot(); applyAdditions(s, [{ id: a, value: +b }]); lines.push(l + ' -> slot ' + before); } catch (e) { lines.push(l + ' -> ' + code(e.message)); } }
}
fs.writeFileSync(path.join(out, 'ops_result.txt'), lines.join('\n') + '\n');
fs.writeFileSync(path.join(out, 'out.sav'), s.buf);
fs.writeFileSync(path.join(out, 'items1.tsv'), itemsDump() + '\n');
// ----- describe() de todo el catalogo y de ids desconocidos
const ids = C.all().map((d) => d.id).concat(['Weapon_Sword_999', 'Armor_999_Upper', 'Armor_999_Lower', 'Armor_999_Head', 'Item_Fruit_Z99', 'SomeKeyThing', 'Animal_Insect_A', 'Item_Cook_C_99', 'Weapon_Bow_9x', 'Foo']);
const dl = ids.map((id) => { const d = C.describe(id); return [id, d.cat, d.group, d.edit, d.max, fold(d.es), fold(d.en), d.known ? 1 : 0, d.armorPart || '-'].join('\t'); });
fs.writeFileSync(path.join(out, 'describe.tsv'), dl.join('\n') + '\n');
console.log('referencia lista en', out, '(', ids.length, 'ids )');
