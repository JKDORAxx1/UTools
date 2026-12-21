// Motor de game_data.sav de Zelda: Breath of the Wild (Wii U), en C puro (sin SDL ni Wii U): se puede probar en un PC.
// Port de save.js / additions.js / catalog.js del "BOTW Save Editor" original.
//
// Formato (big-endian):
//   0x00      uint32  version del guardado
//   0x04...   pares de 8 bytes [hash uint32][valor uint32]; hash = CRC32 del nombre de la variable ("PorchItem", ...)
//   Los arrays repiten el mismo hash una vez por elemento. Un string de 64 bytes ocupa 16 pares (4 bytes por par).
//   No hay checksum: basta con cambiar los valores y guardar.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "botw_catalog.h"

#define BW_SLOTS 420          // ranuras de inventario
#define BW_CHUNKS 16          // 16 x 4 bytes = string de 64 bytes
#define BW_MAX_RUPEES 999999u
#define BW_QTY_MAX 999u
#define BW_SEED_MAX 900u
#define BW_DUR_MAX 99999999u  // tope que permite la app para durabilidad
#define BW_DUR_INF 9999999u   // valor "infinito" (casi imposible de gastar)

enum { BW_OK = 0, BW_E_SMALL = -100, BW_E_FORMAT = -101 };
// errores de bw_check_add
enum { BW_E_UNKNOWN = -1, BW_E_KEY = -2, BW_E_VALUE = -3, BW_E_HAVE_QTY = -4, BW_E_HAVE_UNIQUE = -5, BW_E_LIMIT = -6, BW_E_FULL = -7 };

// grupos (pestanas) y categorias
enum { BG_WEAPONS, BG_BOWS, BG_SHIELDS, BG_ARROWS, BG_MATERIALS, BG_FOOD, BG_ARMOR, BG_KEY, BG_N };
enum { BC_SWORD, BC_LSWORD, BC_SPEAR, BC_BOW, BC_SHIELD, BC_ARROW, BC_ARMOR, BC_DISH, BC_ELIXIR, BC_FRUIT, BC_MUSHROOM, BC_PLANT,
       BC_MEAT, BC_FISH, BC_INSECT, BC_ORE, BC_MONSTER, BC_MATERIAL, BC_WOOD, BC_SEED, BC_ORB, BC_KEY, BC_N };
enum { BE_NONE = 0, BE_QTY = 1, BE_DUR = 2 };   // como se edita un item

static const uint8_t BW_CAT_GROUP[BC_N] = {BG_WEAPONS, BG_WEAPONS, BG_WEAPONS, BG_BOWS, BG_SHIELDS, BG_ARROWS, BG_ARMOR, BG_FOOD, BG_FOOD,
    BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS, BG_MATERIALS,
    BG_MATERIALS, BG_KEY, BG_KEY, BG_KEY};
// Textos en espanol (clave de traduccion TR) de grupos y categorias
static const char *const BW_GROUP_ES[BG_N] = {"Armas", "Arcos", "Escudos", "Flechas", "Materiales", "Comida", "Armaduras", "Objetos clave"};
static const char *const BW_CAT_ES[BC_N] = {"Espadas y armas de 1 mano", "Armas de 2 manos", "Lanzas", "Arcos", "Escudos", "Flechas", "Armaduras",
    "Comida preparada", "Elixires", "Frutas", "Setas", "Plantas", "Carnes", "Pescados", "Insectos y bichos", "Minerales", "Partes de monstruo",
    "Otros ingredientes", "Lena", "Semillas kolog", "Orbes espirituales", "Objetos clave"};
static const char *const BW_CAT_FALLBACK_ES[BC_N] = {"Arma de 1 mano", "Arma de 2 manos", "Lanza", "Arco", "Escudo", "Flecha", "Armadura", "Platillo",
    "Elixir", "Fruta", "Seta", "Planta", "Carne", "Pescado", "Bicho", "Mineral", "Parte de monstruo", "Ingrediente", "Lena", "Semilla", "Orbe", "Objeto"};
static const uint8_t BW_GROUP_LIMIT[BG_N] = {20, 14, 20, 0, 0, 0, 0, 0};   // maximo del juego (0 = sin limite)

// ---------------------------------------------------------------- utilidades
static inline uint32_t bw_rd32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
static inline void bw_wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static inline uint32_t bw_crc32(const char *s) {
    uint32_t c = 0xffffffffu;
    for (; *s; s++) { c ^= (uint8_t)*s; for (int k = 0; k < 8; k++) c = (c & 1) ? (0xedb88320u ^ (c >> 1)) : (c >> 1); }
    return ~c;
}
static inline bool bw_starts(const char *s, const char *p) { return !strncmp(s, p, strlen(p)); }
// Comparacion "natural" sin distinguir mayusculas ("Espada 2" < "Espada 10"), para ordenar listas.
static inline int bw_natcmp(const char *a, const char *b) {
    while (*a && *b) {
        if (*a >= '0' && *a <= '9' && *b >= '0' && *b <= '9') {
            const char *ea = a, *eb = b; while (*ea >= '0' && *ea <= '9') ea++; while (*eb >= '0' && *eb <= '9') eb++;
            const char *za = a, *zb = b; while (*za == '0' && za + 1 < ea) za++; while (*zb == '0' && zb + 1 < eb) zb++;
            long la = ea - za, lb = eb - zb; if (la != lb) return la < lb ? -1 : 1;
            int c = strncmp(za, zb, (size_t)la); if (c) return c < 0 ? -1 : 1;
            a = ea; b = eb; continue;
        }
        int x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return x < y ? -1 : 1;
        a++; b++;
    }
    return *a ? 1 : (*b ? -1 : 0);
}

// ---------------------------------------------------------------- catalogo
static inline const BCatItem *bw_cat_find(const char *id) {
    for (int i = 0; i < BCAT_N; i++) if (BCAT[i].id[0] == id[0] && !strcmp(BCAT[i].id, id)) return &BCAT[i];
    return NULL;
}
static inline bool bw_is_armor_id(const char *id, int *part) {   // ^Armor_\d+_(Head|Upper|Lower)$   part: 0 Head, 1 Upper, 2 Lower
    if (!bw_starts(id, "Armor_")) return false;
    const char *p = id + 6; if (*p < '0' || *p > '9') return false;
    while (*p >= '0' && *p <= '9') p++;
    if (*p++ != '_') return false;
    if (!strcmp(p, "Head")) { if (part) *part = 0; return true; }
    if (!strcmp(p, "Upper")) { if (part) *part = 1; return true; }
    if (!strcmp(p, "Lower")) { if (part) *part = 2; return true; }
    return false;
}
static inline int bw_classify(const char *id) {
    if (bw_starts(id, "Weapon_Sword_")) return BC_SWORD;
    if (bw_starts(id, "Weapon_Lsword_")) return BC_LSWORD;
    if (bw_starts(id, "Weapon_Spear_")) return BC_SPEAR;
    if (bw_starts(id, "Weapon_Bow_")) return BC_BOW;
    if (bw_starts(id, "Weapon_Shield_")) return BC_SHIELD;
    static const char *const arrows[] = {"NormalArrow", "FireArrow", "IceArrow", "ElectricArrow", "AncientArrow", "BombArrow_A", "BrightArrow", "BrightArrowTP"};
    for (int i = 0; i < 8; i++) if (!strcmp(id, arrows[i])) return BC_ARROW;
    if (bw_is_armor_id(id, NULL)) return BC_ARMOR;
    if (bw_starts(id, "Item_Fruit_")) return BC_FRUIT;
    if (bw_starts(id, "Item_Mushroom")) return BC_MUSHROOM;
    if (bw_starts(id, "Item_Plant")) return BC_PLANT;
    if (bw_starts(id, "Item_Meat_")) return BC_MEAT;
    if (bw_starts(id, "Item_Fish")) return BC_FISH;
    if (bw_starts(id, "Item_InsectGet_") || bw_starts(id, "Animal_Insect_")) return BC_INSECT;
    if (bw_starts(id, "Item_Ore_")) return BC_ORE;
    if (bw_starts(id, "Item_Enemy_")) return BC_MONSTER;
    if (bw_starts(id, "Item_Material_") || bw_starts(id, "BeeHome")) return BC_MATERIAL;
    if (!strcmp(id, "Obj_FireWoodBundle")) return BC_WOOD;
    if (bw_starts(id, "Item_Cook_C_")) return BC_ELIXIR;
    if (bw_starts(id, "Item_Cook_") || bw_starts(id, "Item_Roast") || bw_starts(id, "Item_Chilled") || bw_starts(id, "Item_Boiled")) return BC_DISH;
    if (!strcmp(id, "Obj_KorokNuts")) return BC_SEED;
    if (!strcmp(id, "Obj_DungeonClearSeal")) return BC_ORB;
    return BC_KEY;
}
typedef struct {
    uint8_t cat, group, edit; int8_t armorPart;   // armorPart: -1 no es armadura, 0 cabeza, 1 torso, 2 piernas
    bool known; uint32_t max; char es[96], en[96];
} BwDesc;
// Prefijo del id que se quita para mostrar el codigo: Weapon_X_ | Armor_ | Item_X_ | Animal_X_  (X = solo letras)
static inline const char *bw_code_after_prefix(const char *id) {
    const char *p = NULL;
    if (bw_starts(id, "Armor_")) p = id + 6;
    else {
        size_t pl = bw_starts(id, "Weapon_") ? 7 : bw_starts(id, "Item_") ? 5 : bw_starts(id, "Animal_") ? 7 : 0;
        if (pl) { const char *q = id + pl; const char *l = q; while ((*l >= 'A' && *l <= 'Z') || (*l >= 'a' && *l <= 'z')) l++; if (l > q && *l == '_') p = l + 1; }
    }
    return (p && *p) ? p : NULL;
}
static inline void bw_describe(const char *id, BwDesc *d) {
    memset(d, 0, sizeof *d);
    d->cat = (uint8_t)bw_classify(id); d->group = BW_CAT_GROUP[d->cat]; d->armorPart = -1;
    int part = 0; if (bw_is_armor_id(id, &part)) d->armorPart = (int8_t)part;
    const BCatItem *n = bw_cat_find(id);
    if (n) { snprintf(d->es, sizeof d->es, "%s", n->es); snprintf(d->en, sizeof d->en, "%s", n->en); d->known = true; }
    else {
        const char *rest = bw_code_after_prefix(id); char code[80];
        snprintf(code, sizeof code, "%s", rest ? rest : id);
        if (rest) for (char *c = code; *c; c++) if (*c == '_') *c = ' ';
        const char *label = BW_CAT_FALLBACK_ES[d->cat];
        static const char *const part_es[3] = {"Armadura (cabeza)", "Armadura (torso)", "Armadura (piernas)"};
        if (d->armorPart >= 0) label = part_es[d->armorPart];
        snprintf(d->es, sizeof d->es, "%s %s", label, code);
        snprintf(d->en, sizeof d->en, "%s", id);
        if (d->armorPart > 0) {
            char hid[96]; snprintf(hid, sizeof hid, "%s", id); char *u = strrchr(hid, '_'); if (u) strcpy(u, "_Head");
            const BCatItem *h = bw_cat_find(hid);
            if (h && !h->alias) {
                snprintf(d->es, sizeof d->es, "%s - %s", h->es, d->armorPart == 1 ? "torso" : "piernas");
                snprintf(d->en, sizeof d->en, "%s - %s", h->en, d->armorPart == 1 ? "chest" : "legs");
                d->known = true;
            }
        }
    }
    if (d->group == BG_WEAPONS || d->group == BG_BOWS || d->group == BG_SHIELDS) { d->edit = BE_DUR; d->max = BW_DUR_MAX; }
    else if (d->group == BG_ARROWS || d->group == BG_MATERIALS || d->group == BG_FOOD) { d->edit = BE_QTY; d->max = BW_QTY_MAX; }
    else if (d->cat == BC_SEED) { d->edit = BE_QTY; d->max = BW_SEED_MAX; }
    else if (d->cat == BC_ORB) { d->edit = BE_QTY; d->max = BW_QTY_MAX; }
    else { d->edit = BE_NONE; d->max = 0; }
}

// ---------------------------------------------------------------- el archivo
typedef struct {
    uint8_t *buf; size_t len; uint32_t version;     // buf lo reserva quien llama
    uint32_t offItem[BW_SLOTS * BW_CHUNKS], offVal[BW_SLOTS], offEq[BW_SLOTS], offVal2[BW_SLOTS];
    bool hasVal2, hasHearts; uint32_t offRupee, offHearts;
} BwSave;

// Devuelve BW_OK, BW_E_SMALL (archivo demasiado pequeno) o BW_E_FORMAT (no es un game_data.sav de BOTW de Wii U).
static inline int bw_parse(BwSave *s, uint8_t *buf, size_t len) {
    memset(s, 0, sizeof *s); s->buf = buf; s->len = len;
    if (len < 4096) return BW_E_SMALL;
    s->version = bw_rd32(buf);
    const uint32_t hItem = bw_crc32("PorchItem"), hVal = bw_crc32("PorchItem_Value1"), hVal2 = bw_crc32("PorchItem_Value2"),
                   hEq = bw_crc32("PorchItem_EquipFlag"), hRup = bw_crc32("CurrentRupee"), hHrt = bw_crc32("MaxHartValue");
    int nItem = 0, nVal = 0, nEq = 0, nV2 = 0, nRup = 0, nHrt = 0; uint32_t oRup = 0, oHrt = 0;
    for (size_t o = 4; o + 8 <= len; o += 8) {
        uint32_t h = bw_rd32(buf + o);
        if (h == hItem) { if (nItem < BW_SLOTS * BW_CHUNKS) s->offItem[nItem] = (uint32_t)o; nItem++; }
        else if (h == hVal) { if (nVal < BW_SLOTS) s->offVal[nVal] = (uint32_t)o; nVal++; }
        else if (h == hEq) { if (nEq < BW_SLOTS) s->offEq[nEq] = (uint32_t)o; nEq++; }
        else if (h == hVal2) { if (nV2 < BW_SLOTS) s->offVal2[nV2] = (uint32_t)o; nV2++; }
        else if (h == hRup) { oRup = (uint32_t)o; nRup++; }
        else if (h == hHrt) { oHrt = (uint32_t)o; nHrt++; }
    }
    if (nItem != BW_SLOTS * BW_CHUNKS || nVal != BW_SLOTS || nEq != BW_SLOTS || nRup != 1) return BW_E_FORMAT;
    s->hasVal2 = (nV2 == BW_SLOTS);
    s->offRupee = oRup; s->hasHearts = (nHrt == 1); s->offHearts = oHrt;
    return BW_OK;
}
// id del item de una ranura ("" si esta vacia)
static inline void bw_id(const BwSave *s, int slot, char out[65]) {
    uint8_t t[64];
    for (int k = 0; k < BW_CHUNKS; k++) memcpy(t + k * 4, s->buf + s->offItem[slot * BW_CHUNKS + k] + 4, 4);
    int n = 0; while (n < 64 && t[n]) n++;
    memcpy(out, t, (size_t)n); out[n] = 0;
}
static inline uint32_t bw_value(const BwSave *s, int slot) { return bw_rd32(s->buf + s->offVal[slot] + 4); }
static inline bool bw_equipped(const BwSave *s, int slot) { return bw_rd32(s->buf + s->offEq[slot] + 4) == 1; }
static inline bool bw_slot_used(const BwSave *s, int slot) { return s->buf[s->offItem[slot * BW_CHUNKS] + 4] != 0; }   // vacia si el 1er byte del id es 0
// Primera ranura libre tras la ultima ocupada (el inventario se mantiene contiguo). -1 si esta lleno.
static inline int bw_next_free(const BwSave *s) {
    int last = -1; for (int i = BW_SLOTS - 1; i >= 0; i--) if (bw_slot_used(s, i)) { last = i; break; }
    return last + 1 < BW_SLOTS ? last + 1 : -1;
}
static inline bool bw_set_value(BwSave *s, int slot, uint32_t v) {
    if (slot < 0 || slot >= BW_SLOTS || !bw_slot_used(s, slot)) return false;
    bw_wr32(s->buf + s->offVal[slot] + 4, v); return true;
}
static inline uint32_t bw_rupees(const BwSave *s) { return bw_rd32(s->buf + s->offRupee + 4); }
static inline bool bw_set_rupees(BwSave *s, uint32_t v) { if (v > BW_MAX_RUPEES) return false; bw_wr32(s->buf + s->offRupee + 4, v); return true; }
static inline int bw_hearts_quarters(const BwSave *s) { return s->hasHearts ? (int)bw_rd32(s->buf + s->offHearts + 4) : -1; }   // el save guarda cuartos de corazon

// ---------------------------------------------------------------- agregar items
static inline bool bw_valid_id(const char *id) {
    size_t n = strlen(id); if (n < 1 || n > 63) return false;
    for (size_t i = 0; i < n; i++) { char c = id[i]; if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false; }
    return true;
}
// Escribe un item nuevo en la primera ranura libre: nombre, valor, equipado = 0 y dato extra = 0. Devuelve la ranura o -1.
static inline int bw_add_raw(BwSave *s, const char *id, uint32_t value) {
    if (!bw_valid_id(id)) return -1;
    int slot = bw_next_free(s); if (slot < 0) return -1;
    uint8_t name[64]; memset(name, 0, sizeof name); memcpy(name, id, strlen(id));
    for (int k = 0; k < BW_CHUNKS; k++) memcpy(s->buf + s->offItem[slot * BW_CHUNKS + k] + 4, name + k * 4, 4);
    bw_wr32(s->buf + s->offVal[slot] + 4, value);
    bw_wr32(s->buf + s->offEq[slot] + 4, 0);
    if (s->hasVal2) bw_wr32(s->buf + s->offVal2[slot] + 4, 0);
    return slot;
}
static inline bool bw_can_add_desc(const BwDesc *d) { return !(d->group == BG_KEY && d->edit == BE_NONE); }
// Valida (contra el catalogo y el contenido real del archivo) si se puede agregar `id`. Si se puede, *final es el valor que se escribira.
static inline int bw_check_add(const BwSave *s, const char *id, uint32_t req, uint32_t *final) {
    const BCatItem *c = bw_cat_find(id); if (!c || c->alias) return BW_E_UNKNOWN;
    BwDesc d; bw_describe(id, &d);
    if (!bw_can_add_desc(&d)) return BW_E_KEY;
    int present = 0, count = 0; uint32_t tpl = 0; bool hasTpl = false;
    for (int i = 0; i < BW_SLOTS; i++) {
        if (!bw_slot_used(s, i)) continue;
        char cid[65]; bw_id(s, i, cid);
        if (!strcmp(cid, id)) present = 1;
        int cg = BW_CAT_GROUP[bw_classify(cid)];
        if (cg == d.group) {
            count++;
            if (!hasTpl) { BwDesc x; bw_describe(cid, &x); if (x.edit == BE_NONE) { tpl = bw_value(s, i); hasTpl = true; } }
        }
    }
    uint32_t value = req;
    if (d.edit == BE_DUR) { if (!(value >= 1 && value <= BW_DUR_MAX)) return BW_E_VALUE; }
    else if (d.edit == BE_QTY) { if (!(value >= 1 && value <= d.max)) return BW_E_VALUE; if (present) return BW_E_HAVE_QTY; }
    else { if (present) return BW_E_HAVE_UNIQUE; value = hasTpl ? tpl : 1; }   // unicos (armaduras): valor de las que ya tiene el save, o 1
    if (BW_GROUP_LIMIT[d.group] && count >= BW_GROUP_LIMIT[d.group]) return BW_E_LIMIT;
    if (bw_next_free(s) < 0) return BW_E_FULL;
    if (final) *final = value;
    return BW_OK;
}
// Valida y agrega. Devuelve la ranura (>= 0) o un codigo de error negativo de bw_check_add.
static inline int bw_add(BwSave *s, const char *id, uint32_t req) {
    uint32_t v = 0; int r = bw_check_add(s, id, req, &v); if (r != BW_OK) return r;
    int slot = bw_add_raw(s, id, v); return slot < 0 ? BW_E_FULL : slot;
}
// Cuantas ranuras ocupa cada grupo (para mostrar el limite del juego)
static inline int bw_group_count(const BwSave *s, int group) {
    int n = 0; for (int i = 0; i < BW_SLOTS; i++) if (bw_slot_used(s, i)) { char id[65]; bw_id(s, i, id); if (BW_CAT_GROUP[bw_classify(id)] == group) n++; }
    return n;
}
