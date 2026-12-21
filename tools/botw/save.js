'use strict';
/**
 * Motor de lectura/escritura de game_data.sav de Zelda: Breath of the Wild (Wii U).
 *
 * Formato (big-endian):
 *   0x00        uint32  versión del guardado (0x471b, 0x471e ...)
 *   0x04 ...    pares de 8 bytes [hash uint32][valor uint32]
 *               hash = CRC32 del nombre de la variable ("PorchItem", "CurrentRupee"...)
 *   Los arrays se guardan repitiendo el mismo hash una vez por elemento.
 *   Un string de 64 bytes ocupa 16 pares consecutivos (4 bytes por par).
 *   No hay checksum, por lo que basta con cambiar los valores y guardar.
 */
const fs = require('fs');
const path = require('path');

const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  return t;
})();

function crc32(str) {
  let c = 0xffffffff;
  const b = Buffer.from(str, 'latin1');
  for (let i = 0; i < b.length; i++) c = CRC_TABLE[(c ^ b[i]) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

const H = {
  ITEM: crc32('PorchItem'),
  VALUE1: crc32('PorchItem_Value1'),
  VALUE2: crc32('PorchItem_Value2'),
  EQUIP: crc32('PorchItem_EquipFlag'),
  RUPEE: crc32('CurrentRupee'),
  HEARTS: crc32('MaxHartValue'),
};

const SLOT_COUNT = 420;     // ranuras de inventario
const CHUNKS_PER_NAME = 16; // 16 x 4 bytes = string de 64 bytes
const MAX_RUPEES = 999999;

class SaveFormatError extends Error {}

class BotwSave {
  constructor(buffer, filePath) {
    this.buf = Buffer.from(buffer); // copia
    this.filePath = filePath || null;
    this._parse();
  }

  static fromFile(filePath) {
    return new BotwSave(fs.readFileSync(filePath), filePath);
  }

  _parse() {
    const b = this.buf;
    if (b.length < 4096) throw new SaveFormatError('El archivo es demasiado pequeño para ser un game_data.sav de BOTW.');
    this.version = b.readUInt32BE(0);

    const want = new Set(Object.values(H));
    const found = new Map();
    for (let o = 4; o + 8 <= b.length; o += 8) {
      const h = b.readUInt32BE(o);
      if (want.has(h)) {
        let arr = found.get(h);
        if (!arr) found.set(h, (arr = []));
        arr.push(o);
      }
    }
    this.offItem = found.get(H.ITEM) || [];
    this.offVal = found.get(H.VALUE1) || [];
    this.offEq = found.get(H.EQUIP) || [];
    // Opcional: dato extra por ranura (modificador de armas / tinte de armaduras). Se pone a 0 en items nuevos.
    const v2 = found.get(H.VALUE2) || [];
    this.offVal2 = v2.length === SLOT_COUNT ? v2 : null;
    const rup = found.get(H.RUPEE) || [];
    const hrt = found.get(H.HEARTS) || [];

    if (
      this.offItem.length !== SLOT_COUNT * CHUNKS_PER_NAME ||
      this.offVal.length !== SLOT_COUNT ||
      this.offEq.length !== SLOT_COUNT ||
      rup.length !== 1
    ) {
      throw new SaveFormatError(
        'Formato no reconocido. Esta app solo soporta game_data.sav de BOTW para Wii U ' +
          '(los saves de Switch usan otro formato).'
      );
    }
    this.offRupee = rup[0];
    this.offHearts = hrt.length === 1 ? hrt[0] : null;
  }

  _name(slot) {
    const out = Buffer.alloc(CHUNKS_PER_NAME * 4);
    for (let k = 0; k < CHUNKS_PER_NAME; k++) {
      const o = this.offItem[slot * CHUNKS_PER_NAME + k] + 4;
      this.buf.copy(out, k * 4, o, o + 4);
    }
    const z = out.indexOf(0);
    return out.subarray(0, z === -1 ? out.length : z).toString('latin1');
  }

  /** Devuelve solo las ranuras ocupadas. */
  getItems() {
    const items = [];
    for (let i = 0; i < SLOT_COUNT; i++) {
      const id = this._name(i);
      if (!id) continue;
      items.push({
        slot: i,
        id,
        value: this.buf.readUInt32BE(this.offVal[i] + 4),
        equipped: this.buf.readUInt32BE(this.offEq[i] + 4) === 1,
      });
    }
    return items;
  }

  /** Primera ranura libre tras la última ocupada (el inventario se mantiene contiguo). -1 si está lleno. */
  nextFreeSlot() {
    let last = -1;
    for (let i = SLOT_COUNT - 1; i >= 0; i--) if (this._name(i)) { last = i; break; }
    return last + 1 < SLOT_COUNT ? last + 1 : -1;
  }

  /**
   * Agrega un item nuevo al final del inventario.
   * Solo escribe en la ranura libre: nombre (string de 64 bytes), valor (cantidad/durabilidad),
   * equipado = 0 y dato extra = 0. No toca ninguna otra ranura.
   * @returns {number} índice de la ranura usada
   */
  addItem(id, value) {
    if (typeof id !== 'string' || !/^[A-Za-z0-9_]{1,63}$/.test(id)) throw new Error('ID de item inválido: ' + id);
    if (!Number.isInteger(value) || value < 0 || value > 0xffffffff) throw new RangeError('Valor inválido: ' + value);
    const slot = this.nextFreeSlot();
    if (slot < 0) throw new Error('El inventario está lleno (' + SLOT_COUNT + ' ranuras).');
    const name = Buffer.alloc(CHUNKS_PER_NAME * 4); // relleno de ceros = terminador
    name.write(id, 0, 'latin1');
    for (let k = 0; k < CHUNKS_PER_NAME; k++) {
      name.copy(this.buf, this.offItem[slot * CHUNKS_PER_NAME + k] + 4, k * 4, k * 4 + 4);
    }
    this.buf.writeUInt32BE(value >>> 0, this.offVal[slot] + 4);
    this.buf.writeUInt32BE(0, this.offEq[slot] + 4);
    if (this.offVal2) this.buf.writeUInt32BE(0, this.offVal2[slot] + 4);
    return slot;
  }

  getValue(slot) { return this.buf.readUInt32BE(this.offVal[slot] + 4); }

  setValue(slot, value) {
    if (!Number.isInteger(slot) || slot < 0 || slot >= SLOT_COUNT) throw new RangeError('Ranura inválida: ' + slot);
    if (!this._name(slot)) throw new Error('La ranura ' + slot + ' está vacía.');
    if (!Number.isInteger(value) || value < 0 || value > 0xffffffff) throw new RangeError('Valor inválido: ' + value);
    this.buf.writeUInt32BE(value >>> 0, this.offVal[slot] + 4);
  }

  get rupees() { return this.buf.readUInt32BE(this.offRupee + 4); }
  set rupees(v) {
    if (!Number.isInteger(v) || v < 0 || v > MAX_RUPEES) throw new RangeError('Rupias fuera de rango (0-' + MAX_RUPEES + ')');
    this.buf.writeUInt32BE(v, this.offRupee + 4);
  }

  /** Contenedores de corazón (máx. 30). El save guarda cuartos de corazón. */
  get hearts() { return this.offHearts == null ? null : this.buf.readUInt32BE(this.offHearts + 4) / 4; }

  /**
   * Escribe el archivo. Antes crea una copia de seguridad del original.
   * @returns {{file:string, backup:string|null}}
   */
  save(targetPath, opts = {}) {
    const file = targetPath || this.filePath;
    if (!file) throw new Error('No hay ruta de destino.');
    let backup = null;
    if (opts.backupDir && fs.existsSync(file)) {
      fs.mkdirSync(opts.backupDir, { recursive: true });
      const d = new Date();
      const p2 = (n) => String(n).padStart(2, '0');
      const stamp = `${d.getFullYear()}${p2(d.getMonth() + 1)}${p2(d.getDate())}-${p2(d.getHours())}${p2(d.getMinutes())}${p2(d.getSeconds())}`;
      backup = path.join(opts.backupDir, `${opts.backupPrefix || 'game_data'}_${stamp}.sav`);
      fs.copyFileSync(file, backup);
    }
    const tmp = file + '.tmp';
    fs.writeFileSync(tmp, this.buf);
    fs.renameSync(tmp, file);
    return { file, backup };
  }
}

module.exports = { BotwSave, SaveFormatError, crc32, H, SLOT_COUNT, MAX_RUPEES };
