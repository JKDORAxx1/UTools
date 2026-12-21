// rawfs.h - acceso raw de SOLO LECTURA a dispositivos de la Wii U (via FSA/Mocha).
//  * Espacio total/libre de una particion FAT32 (la SD, fisica o emulada) leyendo la FAT directamente.
//    El driver FAT32 de la Wii U se queda ~20 s bloqueado al pedirle el espacio libre (FSAGetFreeSpaceSize),
//    por eso wut/libmocha no implementan statvfs en la SD; leer la FAT por raw tarda una fraccion de segundo.
//  * Lector exFAT (pendrive/disco USB que la Wii U no monta): MBR / GPT / superfloppy, directorios y archivos.
// Requiere que el fichero que lo incluya ya tenga FSAClientHandle, FSError y FSAEx_RawOpenEx/ReadEx/CloseEx.
#pragma once
#include "lang.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <strings.h>

#define RAW_CHUNK 2048          // sectores de 512 B por lectura (1 MB)

static inline uint32_t rf16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static inline uint32_t rf32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static inline uint64_t rf64(const uint8_t *p) { return (uint64_t)rf32(p) | ((uint64_t)rf32(p + 4) << 32); }

// ---------------------------------------------------------------- dispositivo raw
// ss = tamano de sector REAL del dispositivo (512, o 4096 en discos/pendrives 4Kn); scale = ss / 512.
// Todo el codigo trabaja en sectores "virtuales" de 512 B: raw_read traduce al tamano real. Los LBA que vienen de tablas de
// particiones (MBR/GPT) estan en sectores reales, asi que se multiplican por scale (macro RSC).
typedef struct { FSAClientHandle c; int32_t h; bool open, nodirect; uint8_t *buf; uint32_t lim; int err; uint32_t ss, scale; int perr[4]; } Raw;
static const uint32_t RAW_SS_TRY[4] = {512, 4096, 2048, 1024};
#define RSC(r) ((uint64_t)((r)->scale ? (r)->scale : 1))

static bool raw_open(Raw *r, FSAClientHandle c, const char *dev) {
    memset(r, 0, sizeof *r); int32_t h = -1;
    int e = (int)FSAEx_RawOpenEx(c, dev, &h);
    if (e < 0 || h < 0) { r->err = e; return false; }
    r->buf = (uint8_t *)memalign(0x40, (size_t)RAW_CHUNK * 512);
    if (!r->buf) { FSAEx_RawCloseEx(c, h); r->err = -1; return false; }
    r->c = c; r->h = h; r->open = true; r->lim = RAW_CHUNK; r->ss = 512; r->scale = 1;
    // Detecta el tamano de sector: prueba a leer el sector 0 con cada tamano de bloque hasta que el sistema lo acepte.
    for (int i = 0; i < 4; i++) {
        int er = (int)FSAEx_RawReadEx(c, r->buf, RAW_SS_TRY[i], 1, 0, h); r->perr[i] = er;
        if (er >= 0) { r->ss = RAW_SS_TRY[i]; r->scale = r->ss / 512; break; }
    }
    return true;
}
static void raw_close(Raw *r) {
    if (r->open) FSAEx_RawCloseEx(r->c, r->h);
    free(r->buf); memset(r, 0, sizeof *r);
}
// Lee n sectores de 512 B (virtuales) desde lba a dst. Si el sistema rechaza lecturas grandes, reintenta con bloques menores.
static bool raw_read(Raw *r, uint64_t lba, uint32_t n, void *dst) {
    uint8_t *d = (uint8_t *)dst; uint32_t sc = r->scale ? r->scale : 1, ss = sc * 512;
    while (n) {
        uint64_t first = lba / sc; uint32_t off = (uint32_t)(lba % sc);               // off en sectores de 512 dentro del sector real
        uint32_t maxdev = r->lim / sc; if (!maxdev) maxdev = 1;
        uint32_t dev = (off + n + sc - 1) / sc; if (dev > maxdev) dev = maxdev;
        // Lectura directa al destino (sin pasar por el buffer intermedio) cuando es seguro: sectores de 512 B y destino alineado.
        if (sc == 1 && off == 0 && !r->nodirect && !((uintptr_t)d & 0x3F)) {
            int de = (int)FSAEx_RawReadEx(r->c, d, ss, dev, first, r->h);
            if (de >= 0) { d += (size_t)dev * 512; lba += dev; n -= dev; continue; }
            r->nodirect = true;                                  // si falla una vez, se usa siempre el buffer intermedio
        }
        int e = (int)FSAEx_RawReadEx(r->c, r->buf, ss, dev, first, r->h);
        if (e < 0) { if (r->lim > 8 * sc) { r->lim = r->lim > 128 ? 128 : r->lim / 2; if (r->lim < sc) r->lim = sc; continue; } r->err = e; return false; }
        uint32_t avail = dev * sc - off, take = n < avail ? n : avail;
        memcpy(d, r->buf + (size_t)off * 512, (size_t)take * 512); d += (size_t)take * 512; lba += take; n -= take;
    }
    return true;
}

// ---------------------------------------------------------------- FAT32: espacio
typedef struct { uint32_t bps, spc, rsv, nfat, fatsz, scale; uint64_t clusters, base; } Fat32;
static bool fat32_parse(const uint8_t *b, uint64_t base, Fat32 *f) {
    uint32_t bps = rf16(b + 11), spc = b[13], rsv = rf16(b + 14), nfat = b[16];
    if (bps != 512 && bps != 1024 && bps != 2048 && bps != 4096) return false;
    if (!spc || (spc & (spc - 1)) || !rsv || !nfat) return false;
    if (rf16(b + 22) != 0 || rf16(b + 17) != 0) return false;                 // FAT12/16
    if (memcmp(b + 82, "FAT32", 5)) return false;
    uint32_t fatsz = rf32(b + 36), t16 = rf16(b + 19), t32 = rf32(b + 32);
    uint64_t tot = t16 ? t16 : t32;
    if (!fatsz || !tot || tot <= rsv + (uint64_t)nfat * fatsz) return false;
    uint64_t clusters = (tot - rsv - (uint64_t)nfat * fatsz) / spc;
    if (clusters < 65525) return false;
    f->bps = bps; f->spc = spc; f->rsv = rsv; f->nfat = nfat; f->fatsz = fatsz; f->scale = bps / 512;
    f->clusters = clusters; f->base = base;
    return true;
}
// Cuenta los clusters libres recorriendo la FAT (entradas a 0). Devuelve false si falla una lectura.
static bool fat32_space(Raw *r, const Fat32 *f, uint64_t *total, uint64_t *freeb) {
    uint64_t entries = f->clusters + 2, sectors = (entries * 4 + 511) / 512, lba = f->base + (uint64_t)f->rsv * f->scale;
    uint8_t *tmp = (uint8_t *)malloc((size_t)RAW_CHUNK * 512); if (!tmp) return false;
    uint64_t freec = 0, idx = 0;
    for (uint64_t off = 0; off < sectors;) {
        uint32_t k = (sectors - off) > RAW_CHUNK ? RAW_CHUNK : (uint32_t)(sectors - off);
        if (!raw_read(r, lba + off, k, tmp)) { free(tmp); return false; }
        for (uint32_t i = 0; i < k * 128u; i++, idx++) {
            if (idx < 2 || idx >= entries) continue;
            const uint8_t *p = tmp + (size_t)i * 4;
            if (!(p[0] | p[1] | p[2] | (p[3] & 0x0F))) freec++;
        }
        off += k;
    }
    free(tmp);
    *total = f->clusters * f->spc * f->bps; *freeb = freec * f->spc * f->bps;
    return true;
}

// ---------------------------------------------------------------- exFAT
typedef struct {
    Raw *raw; uint64_t part_lba, fat_lba, heap_lba, total_bytes; uint32_t spc, cb, clusters, root;
    uint8_t *fatc; uint64_t fatc_base; bool fatc_ok;
} XVol;

static bool xvol_parse(XVol *v, Raw *raw, uint64_t part_lba, const uint8_t *b) {
    if (memcmp(b + 3, "EXFAT   ", 8)) return false;
    uint32_t bs = b[108], ss = b[109];
    if (bs < 9 || bs > 12 || bs + ss > 25) return false;
    uint32_t fatoff = rf32(b + 80), heapoff = rf32(b + 88), cc = rf32(b + 92), root = rf32(b + 96), scale = 1u << (bs - 9);
    if (!fatoff || !heapoff || !cc || root < 2) return false;
    v->raw = raw; v->part_lba = part_lba; v->fat_lba = part_lba + (uint64_t)fatoff * scale;
    v->heap_lba = part_lba + (uint64_t)heapoff * scale; v->spc = (1u << ss) * scale; v->cb = v->spc * 512;
    v->clusters = cc; v->root = root; v->total_bytes = rf64(b + 72) << bs; v->fatc = NULL; v->fatc_ok = false;
    return true;
}
static void xvol_free(XVol *v) { free(v->fatc); v->fatc = NULL; v->fatc_ok = false; }
static bool xvalid(const XVol *v, uint32_t c) { return c >= 2 && c < v->clusters + 2; }
// Siguiente cluster de la cadena FAT (0xFFFFFFFF si hay error / fin).
static uint32_t xfat_next(XVol *v, uint32_t cl) {
    if (!xvalid(v, cl)) return 0xFFFFFFFFu;
    uint64_t sec = v->fat_lba + ((uint64_t)cl * 4) / 512, base = sec & ~255ULL;
    if (!v->fatc) { v->fatc = (uint8_t *)malloc(256 * 512); if (!v->fatc) return 0xFFFFFFFFu; }
    if (!v->fatc_ok || v->fatc_base != base) {
        if (!raw_read(v->raw, base, 256, v->fatc)) { v->fatc_ok = false; return 0xFFFFFFFFu; }
        v->fatc_base = base; v->fatc_ok = true;
    }
    return rf32(v->fatc + (sec - base) * 512 + ((uint64_t)cl * 4) % 512);
}

typedef struct { XVol *v; uint32_t cur; bool contig; uint64_t size, pos; } XStream;
static void xs_open(XStream *s, XVol *v, uint32_t first, bool contig, uint64_t size) { s->v = v; s->cur = first; s->contig = contig; s->size = size; s->pos = 0; }
static uint32_t xs_step(XStream *s, uint32_t cl) { return s->contig ? cl + 1 : xfat_next(s->v, cl); }
// Lee hasta len bytes (secuencial). Devuelve los bytes leidos o -1 si hay error.
static int64_t xs_read(XStream *s, uint8_t *dst, uint32_t len) {
    XVol *v = s->v; uint64_t rem = s->size - s->pos; if (len > rem) len = (uint32_t)rem;
    uint32_t done = 0;
    while (done < len) {
        if (!xvalid(v, s->cur)) return -1;
        uint32_t cb = v->cb, off = (uint32_t)(s->pos % cb), want = len - done, run = cb - off, cl = s->cur;
        while (run < want && run < (uint32_t)RAW_CHUNK * 512) {          // agrupa clusters consecutivos en una sola lectura
            uint32_t nx = s->contig ? cl + 1 : xfat_next(v, cl);
            if (nx != cl + 1 || !xvalid(v, nx)) break;
            run += cb; cl = nx;
        }
        uint32_t take = want < run ? want : run, lead = off % 512, nsec = (lead + take + 511) / 512;
        uint64_t lba = v->heap_lba + (uint64_t)(s->cur - 2) * v->spc + off / 512;
        if (lead == 0 && (take % 512) == 0) { if (!raw_read(v->raw, lba, nsec, dst + done)) return -1; }
        else {
            uint8_t *tmp = (uint8_t *)malloc((size_t)nsec * 512); if (!tmp) return -1;
            if (!raw_read(v->raw, lba, nsec, tmp)) { free(tmp); return -1; }
            memcpy(dst + done, tmp + lead, take); free(tmp);
        }
        done += take; s->pos += take;
        for (uint32_t i = 0, adv = (off + take) / cb; i < adv; i++) s->cur = xs_step(s, s->cur);
    }
    return done;
}

typedef struct { char name[112]; bool dir; uint32_t first; uint64_t size; bool contig; } XEnt;

static void utf16_to_utf8(const uint16_t *u, int n, char *out, size_t cap) {
    size_t o = 0;
    for (int i = 0; i < n; i++) {
        uint32_t c = u[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00); i++; }
        if (c < 0x80) { if (o + 1 >= cap) break; out[o++] = (char)c; }
        else if (c < 0x800) { if (o + 2 >= cap) break; out[o++] = 0xC0 | (c >> 6); out[o++] = 0x80 | (c & 0x3F); }
        else if (c < 0x10000) { if (o + 3 >= cap) break; out[o++] = 0xE0 | (c >> 12); out[o++] = 0x80 | ((c >> 6) & 0x3F); out[o++] = 0x80 | (c & 0x3F); }
        else { if (o + 4 >= cap) break; out[o++] = 0xF0 | (c >> 18); out[o++] = 0x80 | ((c >> 12) & 0x3F); out[o++] = 0x80 | ((c >> 6) & 0x3F); out[o++] = 0x80 | (c & 0x3F); }
    }
    out[o] = 0;
}
// Carga un directorio completo en memoria. size == 0 -> longitud segun la cadena FAT (directorio raiz).
static uint8_t *xdir_load(XVol *v, uint32_t first, bool contig, uint64_t size, uint64_t *outlen) {
    if (size == 0) { uint32_t c = first, n = 0; while (xvalid(v, c) && n < 65536) { n++; c = xfat_next(v, c); } size = (uint64_t)n * v->cb; }
    if (size == 0 || size > (16u << 20)) return NULL;
    uint8_t *buf = (uint8_t *)malloc((size_t)size); if (!buf) return NULL;
    XStream s; xs_open(&s, v, first, contig, size);
    if (xs_read(&s, buf, (uint32_t)size) != (int64_t)size) { free(buf); return NULL; }
    *outlen = size; return buf;
}
// Interpreta los conjuntos de entradas 0x85 (archivo) + 0xC0 (flujo) + 0xC1 (nombre).
static int xdir_parse(const uint8_t *d, uint64_t len, XEnt *out, int max) {
    int n = 0;
    for (uint64_t i = 0; i + 32 <= len && n < max;) {
        uint8_t t = d[i]; if (t == 0) break;
        if (t != 0x85) { i += 32; continue; }
        uint32_t sec = d[i + 1], attr = rf16(d + i + 4);
        if (sec < 2 || i + 32ULL * (sec + 1) > len || d[i + 32] != 0xC0) { i += 32; continue; }
        const uint8_t *st = d + i + 32; XEnt *e = &out[n]; memset(e, 0, sizeof *e);
        e->dir = (attr & 0x10) != 0; e->contig = (st[1] & 2) != 0; e->first = rf32(st + 20); e->size = rf64(st + 24);
        int nl = st[3], k = 0; uint16_t u[256];
        for (uint32_t j = 2; j <= sec && k < nl; j++) {
            const uint8_t *ne = d + i + 32ULL * j; if (ne[0] != 0xC1) break;
            for (int m = 0; m < 15 && k < nl; m++) u[k++] = (uint16_t)rf16(ne + 2 + 2 * m);
        }
        utf16_to_utf8(u, k, e->name, sizeof e->name);
        if (e->name[0]) n++;
        i += 32ULL * (sec + 1);
    }
    return n;
}
static XEnt *xlist(XVol *v, uint32_t first, bool contig, uint64_t size, int *n) {
    uint64_t len = 0; uint8_t *d = xdir_load(v, first, contig, size, &len); *n = 0; if (!d) return NULL;
    int max = 8192; XEnt *e = (XEnt *)malloc(sizeof(XEnt) * (size_t)max); if (!e) { free(d); return NULL; }
    *n = xdir_parse(d, len, e, max); free(d); return e;
}

// Bytes libres segun el bitmap de asignacion (entrada 0x81 del directorio raiz).
static bool xvol_free_bytes(XVol *v, uint64_t *freeb) {
    uint64_t len = 0; uint8_t *d = xdir_load(v, v->root, false, 0, &len); if (!d) return false;
    uint32_t bfirst = 0; uint64_t bsize = 0; bool found = false;
    for (uint64_t i = 0; i + 32 <= len; i += 32) {
        if (d[i] == 0) break;
        if (d[i] == 0x81 && !(d[i + 1] & 1)) { bfirst = rf32(d + i + 20); bsize = rf64(d + i + 24); found = true; break; }
    }
    free(d); if (!found || !xvalid(v, bfirst) || bsize == 0 || bsize > (64u << 20)) return false;
    uint8_t *bm = (uint8_t *)malloc((size_t)bsize); if (!bm) return false;
    XStream s; xs_open(&s, v, bfirst, false, bsize);
    if (xs_read(&s, bm, (uint32_t)bsize) != (int64_t)bsize) { free(bm); return false; }
    uint64_t freec = 0;
    for (uint32_t c = 0; c < v->clusters; c++) if (!(bm[c >> 3] & (1u << (c & 7)))) freec++;
    free(bm); *freeb = freec * v->cb; return true;
}

// ---------------------------------------------------------------- localizar un volumen exFAT en un dispositivo
// Busca el BPB exFAT en el sector 0 (superfloppy), en las particiones MBR o en las GPT.
static bool xvol_find(XVol *v, Raw *raw) {
    uint8_t s0[512], b[512];
    if (!raw_read(raw, 0, 1, s0)) return false;
    if (xvol_parse(v, raw, 0, s0)) return true;
    if (s0[510] != 0x55 || (s0[511] != 0xAA && s0[511] != 0xAB)) return false;
    bool gpt = false;
    for (int i = 0; i < 4; i++) {
        const uint8_t *pe = s0 + 446 + i * 16; uint8_t t = pe[4]; uint32_t first = rf32(pe + 8), cnt = rf32(pe + 12);
        if (t == 0xEE) { gpt = true; continue; }
        if (!t || !first || !cnt) continue;
        if (raw_read(raw, first * RSC(raw), 1, b) && xvol_parse(v, raw, first * RSC(raw), b)) return true;
    }
    if (gpt) {
        uint8_t h[512]; if (!raw_read(raw, RSC(raw), 1, h) || memcmp(h, "EFI PART", 8)) return false;
        uint64_t plba = rf64(h + 72) * RSC(raw); uint32_t np = rf32(h + 80), es = rf32(h + 84);
        if (np > 128) np = 128;
        if (es < 128 || es > 512 || !np) return false;
        uint32_t secs = (np * es + 511) / 512; uint8_t *tab = (uint8_t *)malloc((size_t)secs * 512); if (!tab) return false;
        bool ok = false;
        if (raw_read(raw, plba, secs, tab)) for (uint32_t i = 0; i < np && !ok; i++) {
            const uint8_t *pe = tab + (size_t)i * es; bool empty = true; for (int k = 0; k < 16; k++) if (pe[k]) { empty = false; break; }
            if (empty) continue;
            uint64_t first = rf64(pe + 32) * RSC(raw); if (!first) continue;
            if (raw_read(raw, first, 1, b) && xvol_parse(v, raw, first, b)) ok = true;
        }
        free(tab); return ok;
    }
    return false;
}

// ---------------------------------------------------------------- paquetes WUP en el volumen
typedef struct { char rel[176]; uint32_t first; uint64_t size; bool contig; } XFile;
typedef struct { char name[104]; XFile *f; int nf, cap; uint64_t total; bool valid; } XPkg;

static bool x_ends(const char *s, const char *suf) { size_t a = strlen(s), b = strlen(suf); return a >= b && !strcasecmp(s + a - b, suf); }
static bool xpkg_add(XPkg *p, const char *rel, const XEnt *e) {
    if (p->nf == p->cap) { int nc = p->cap ? p->cap * 2 : 64; XFile *nf = (XFile *)realloc(p->f, sizeof(XFile) * (size_t)nc); if (!nf) return false; p->f = nf; p->cap = nc; }
    XFile *f = &p->f[p->nf++]; snprintf(f->rel, sizeof f->rel, "%s", rel); f->first = e->first; f->size = e->size; f->contig = e->contig; p->total += e->size;
    return true;
}
static void xpkg_free(XPkg *p) { free(p->f); memset(p, 0, sizeof *p); }
static void xcollect(XVol *v, const XEnt *dir, const char *prefix, int depth, XPkg *p, bool *tmd, bool *tik, bool *app) {
    int n = 0; XEnt *l = xlist(v, dir->first, dir->contig, dir->size, &n); if (!l) return;
    for (int i = 0; i < n; i++) {
        char rel[176]; snprintf(rel, sizeof rel, "%s%s", prefix, l[i].name);
        if (l[i].dir) { if (depth < 3) { char sub[176]; snprintf(sub, sizeof sub, "%s/", rel); xcollect(v, &l[i], sub, depth + 1, p, tmd, tik, app); } continue; }
        if (!strcasecmp(rel, "title.tmd")) *tmd = true;
        if (!strcasecmp(rel, "title.tik")) *tik = true;
        if (x_ends(rel, ".app")) *app = true;
        xpkg_add(p, rel, &l[i]);
    }
    free(l);
}
static bool x_skip(const char *n) {
    return !n[0] || n[0] == '.' || n[0] == '$' || !strcasecmp(n, "System Volume Information") || !strcasecmp(n, "LOST.DIR") ||
           !strcasecmp(n, "Android") || !strcasecmp(n, "wiiu");
}
static void xscan_rec(XVol *v, XEnt *ents, int n, int depth, XPkg *out, int *np, int max) {
    for (int i = 0; i < n && *np < max; i++) {
        if (!ents[i].dir || x_skip(ents[i].name)) continue;
        int m = 0; XEnt *sub = xlist(v, ents[i].first, ents[i].contig, ents[i].size, &m); if (!sub) continue;
        bool direct = false;
        for (int k = 0; k < m; k++) if (!sub[k].dir && (x_ends(sub[k].name, ".tmd") || x_ends(sub[k].name, ".tik") || x_ends(sub[k].name, ".app"))) { direct = true; break; }
        if (direct) {
            XPkg *p = &out[*np]; memset(p, 0, sizeof *p); snprintf(p->name, sizeof p->name, "%s", ents[i].name);
            bool tmd = false, tik = false, app = false; xcollect(v, &ents[i], "", 0, p, &tmd, &tik, &app);
            p->valid = tmd && tik && app;
            if (p->nf) (*np)++; else xpkg_free(p);
        } else if (depth < 3) xscan_rec(v, sub, m, depth + 1, out, np, max);
        free(sub);
    }
}
// Devuelve el numero de paquetes WUP encontrados en el volumen.
static int xscan(XVol *v, XPkg *out, int max) {
    int n = 0, np = 0; XEnt *root = xlist(v, v->root, false, 0, &n); if (!root) return 0;
    xscan_rec(v, root, n, 0, out, &np, max); free(root); return np;
}

// ---------------------------------------------------------------- descripcion de un dispositivo (diagnostico)
static const char *fs_name_at(const uint8_t *b) {
    if (!memcmp(b + 3, "EXFAT   ", 8)) return "exFAT";
    if (!memcmp(b + 3, "NTFS    ", 8)) return "NTFS";
    if (!memcmp(b + 82, "FAT32", 5)) return "FAT32";
    if (!memcmp(b + 54, "FAT", 3)) return "FAT16";
    return NULL;
}
static void fmt_gb(uint64_t bytes, char *o, size_t n) {
    double g = (double)bytes / 1073741824.0;
    if (g >= 1000) snprintf(o, n, "%.2f TB", g / 1024.0); else if (g >= 1) snprintf(o, n, "%.1f GB", g); else snprintf(o, n, "%.0f MB", g * 1024.0);
}
// Resume el contenido del dispositivo: sin particiones / MBR / GPT, y el sistema de archivos de cada particion.
static void raw_describe(Raw *r, char *out, size_t n) {
    uint8_t b[512], p[512]; out[0] = 0;
    if (!raw_read(r, 0, 1, b)) { snprintf(out, n, TR("sin lectura (bloque 512:%d 4K:%d 2K:%d 1K:%d)"), r->perr[0], r->perr[1], r->perr[2], r->perr[3]); return; }
    const char *fs = fs_name_at(b);
    if (fs) { snprintf(out, n, TR("%s directo, sin particiones"), fs); return; }
    bool zero = true; for (int i = 0; i < 512; i++) if (b[i]) { zero = false; break; }
    if (zero) { snprintf(out, n, TR("vacio (todo a cero)")); return; }
    if (b[510] != 0x55 || b[511] != 0xAA) { snprintf(out, n, TR("sin reconocer (puede ser WFS u otro formato)")); return; }
    size_t o = 0; char sz[24];
    if (b[450] == 0xEE) {                                              // GPT
        uint8_t h[512]; o += snprintf(out + o, n - o, "GPT:");
        if (!raw_read(r, RSC(r), 1, h) || memcmp(h, "EFI PART", 8)) { snprintf(out + o, n - o, TR(" cabecera ilegible")); return; }
        uint64_t plba = rf64(h + 72) * RSC(r); uint32_t np = rf32(h + 80), es = rf32(h + 84);
        if (es < 128 || es > 512 || !np) return; if (np > 8) np = 8;
        uint8_t *tab = (uint8_t *)malloc(4096); if (!tab) return;
        if (raw_read(r, plba, 8, tab)) for (uint32_t i = 0; i < np && o + 30 < n; i++) {
            const uint8_t *pe = tab + (size_t)i * es; uint64_t f = rf64(pe + 32), l = rf64(pe + 40); bool e = true; for (int k = 0; k < 16; k++) if (pe[k]) { e = false; break; }
            if (e || !f) continue; fmt_gb((l - f + 1) * 512 * RSC(r), sz, sizeof sz);
            const char *pf = (raw_read(r, f * RSC(r), 1, p) ? fs_name_at(p) : NULL);
            o += snprintf(out + o, n - o, " [p%u %s %s]", i + 1, pf ? pf : "?", sz);
        }
        free(tab); return;
    }
    o += snprintf(out + o, n - o, "MBR:");
    bool any = false;
    for (int i = 0; i < 4 && o + 30 < n; i++) {
        const uint8_t *pe = b + 446 + i * 16; uint8_t t = pe[4]; uint32_t f = rf32(pe + 8), c = rf32(pe + 12);
        if (!t || !f) continue; any = true; fmt_gb((uint64_t)c * 512 * RSC(r), sz, sizeof sz);
        const char *pf = (raw_read(r, (uint64_t)f * RSC(r), 1, p) ? fs_name_at(p) : NULL);
        o += snprintf(out + o, n - o, " [p%d %02X %s %s]", i + 1, t, pf ? pf : "?", sz);
    }
    if (!any) snprintf(out + o, n - o, TR(" sin particiones"));
}
