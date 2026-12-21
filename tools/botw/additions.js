'use strict';
const C = require('./catalog');

/**
 * Agrega items nuevos validando todo contra el catálogo y el contenido real del archivo
 * (no se confía en lo que diga la interfaz). Si algo falla, no se escribe nada.
 */
function applyAdditions(s, additions) {
  if (!Array.isArray(additions) || !additions.length) return;
  const items = s.getItems();
  const present = new Set(items.map((i) => i.id));
  const counts = {};
  for (const it of items) { const g = C.describe(it.id).group; counts[g] = (counts[g] || 0) + 1; }
  for (const a of additions) {
    if (!a || !C.has(a.id)) throw new Error('Item desconocido, no se agrega: ' + (a && a.id));
    const d = C.describe(a.id);
    if (!C.canAdd(d)) throw new Error('Los objetos clave no se pueden agregar: ' + d.es);
    const mode = C.addMode(d);
    let value = Math.round(Number(a.value));
    if (mode === 'dur') {
      if (!(value >= 1 && value <= C.DUR_MAX)) throw new Error('Durabilidad inválida para ' + d.es);
    } else if (mode === 'qty') {
      if (!(value >= 1 && value <= d.max)) throw new Error('Cantidad inválida para ' + d.es + ' (1-' + d.max + ')');
      if (present.has(a.id)) throw new Error(d.es + ' ya está en el inventario: edita su cantidad en lugar de agregarlo.');
    } else {
      if (present.has(a.id)) throw new Error(d.es + ' ya está en el inventario.');
      // Items únicos (armaduras): se copia el valor que usan las que ya tiene el save; si no hay ninguna, 1.
      const tpl = items.find((i) => { const x = C.describe(i.id); return x.group === d.group && x.edit === 'none'; });
      value = tpl ? tpl.value : 1;
    }
    const limit = C.GROUP_LIMITS[d.group];
    if (limit && (counts[d.group] || 0) >= limit) {
      const gl = C.GROUPS.find((g) => g.id === d.group).label.toLowerCase();
      throw new Error('No se puede agregar ' + d.es + ': el límite del juego es de ' + limit + ' ' + gl + '.');
    }
    s.addItem(a.id, value);
    present.add(a.id); counts[d.group] = (counts[d.group] || 0) + 1;
  }
}

module.exports = { applyAdditions };
