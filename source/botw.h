// Extras > Editor de BOTW: edita las partidas de Zelda: Breath of the Wild (Wii U) que hay en el disco duro (o en la memoria interna).
// Se incluye desde main.c (usa sus funciones de dibujo y entrada). El motor del archivo esta en botw_save.h (sin dependencias de la consola).
//
// Pantallas: S_EXTRAS (lista de extras) -> S_BOTW_SEL (elegir partida) -> S_BOTW_ED (inventario por pestanas)
//            -> S_BOTW_VAL (editar un valor) / S_BOTW_QUICK (acciones rapidas) / S_BOTW_ADD (agregar items) / S_BOTW_SAVEQ (guardar).
// Antes de escribir siempre se guarda una copia del archivo original en sd:/wiiu/apps/Utools/BOTW_Backup y despues se verifica lo escrito.
#include <time.h>
#include "botw_save.h"

#define BW_BACKUP_DIR APPDIR "/BOTW_Backup"

// ---------------------------------------------------------------- lista de Extras (aqui se agregan mas en el futuro)
typedef struct { int icon; const char *title, *desc; void (*open)(void); } ExtraItem;
static void bw_open_entry(void);
static void bw_add_enter(void);
static const ExtraItem EXTRAS[] = {
    {22, "Editor de BOTW", "Edita las partidas de Zelda: Breath of the Wild del disco duro", bw_open_entry},
};
#define EXTRAS_N ((int)(sizeof EXTRAS / sizeof EXTRAS[0]))
static int exsel, extop;

// ---------------------------------------------------------------- utilidades
static void bw_fmt(uint32_t v, char *o, size_t n) {   // 1234567 -> 1.234.567 (ES) / 1,234,567 (EN)
    char t[16]; snprintf(t, sizeof t, "%u", (unsigned)v);
    size_t L = strlen(t), j = 0; char sep = g_lang == LANG_EN ? ',' : '.';
    for (size_t i = 0; i < L && j + 2 < n; i++) { if (i && (L - i) % 3 == 0) o[j++] = sep; o[j++] = t[i]; }
    o[j] = 0;
}
static const char *bw_name(const BwDesc *d) { return g_lang == LANG_EN ? d->en : d->es; }
static void bw_badge(int x, int y, const char *label, Col c) {
    int w = tw(F_XS, label) + 22; rrect(x, y, w, 26, 13, c); txt(F_XS, label, x + w / 2, y + 26 / 2 - fh(F_XS) / 2, C_WHITE, 1);
}
static int bw_badge_w(const char *label) { return tw(F_XS, label) + 22 + 8; }

// ---------------------------------------------------------------- buscar partidas
typedef struct { char dev[4]; uint32_t title; char region[4]; char acc[12], accname[40]; int slot; char path[200]; time_t mtime; uint64_t size; } BwRef;
#define BW_MAXREF 48
static BwRef BS[BW_MAXREF]; static int nBS, bssel, bstop;
static void bw_scan(void) {
    nBS = 0;
    static const struct { uint32_t t; const char *r; } T3[3] = {{0x101c9400u, "USA"}, {0x101c9500u, "EUR"}, {0x10162b00u, "JPN"}};
    static const char *const DV[2] = {"usb", "mlc"};
    for (int d = 0; d < 2; d++) for (int g = 0; g < 3; g++) {
        char base[120]; snprintf(base, sizeof base, "%s:/usr/save/00050000/%08x/user", DV[d], (unsigned)T3[g].t);
        char ids[MAXACC][12]; int na = list_accounts(base, ids, MAXACC);
        for (int a = 0; a < na; a++) {
            char ad[160]; snprintf(ad, sizeof ad, "%s/%s", base, ids[a]);
            DIR *dp = opendir(ad); if (!dp) continue;
            int slots[24], ns = 0; struct dirent *e;
            while ((e = readdir(dp)) && ns < 24) {
                const char *q = e->d_name; size_t L = strlen(q); if (!L || L > 2) continue;
                bool dg = true; for (size_t i = 0; i < L; i++) if (q[i] < '0' || q[i] > '9') dg = false;
                if (dg) slots[ns++] = atoi(q);
            }
            closedir(dp);
            for (int i = 1; i < ns; i++) { int v = slots[i], j = i - 1; while (j >= 0 && slots[j] > v) { slots[j + 1] = slots[j]; j--; } slots[j + 1] = v; }
            char nm[40]; account_name(ids[a], nm, sizeof nm);
            for (int i = 0; i < ns && nBS < BW_MAXREF; i++) {
                BwRef *r = &BS[nBS]; snprintf(r->path, sizeof r->path, "%s/%d/game_data.sav", ad, slots[i]);
                struct stat sb; if (stat(r->path, &sb) != 0 || sb.st_size < 4096) continue;
                snprintf(r->dev, sizeof r->dev, "%s", DV[d]); r->title = T3[g].t; snprintf(r->region, sizeof r->region, "%s", T3[g].r);
                snprintf(r->acc, sizeof r->acc, "%s", ids[a]); snprintf(r->accname, sizeof r->accname, "%s", nm); r->slot = slots[i];
                r->mtime = sb.st_mtime; r->size = (uint64_t)sb.st_size; nBS++;
            }
        }
    }
}

// ---------------------------------------------------------------- archivo cargado e inventario
typedef struct { int slot; char id[65]; uint32_t val, orig; bool eq, isnew; BwDesc d; } BwRow;
static BwRow BR[BW_SLOTS]; static int nBR;
static int BV[BW_SLOTS], nBV;                       // filas de la pestana actual (indices de BR), ordenadas por nombre
static uint8_t *bw_buf, *bw_orig; static size_t bw_len; static BwSave BSV, BOR; static BwRef *bw_ref;
static int bw_tab, bw_sel, bw_top;
static uint32_t bw_gen = 1;                         // cambia cada vez que cambia el inventario (invalida estados cacheados)

static void bw_free(void) { free(bw_buf); free(bw_orig); bw_buf = bw_orig = NULL; bw_len = 0; bw_ref = NULL; }
static int bw_cmp_rows(const void *a, const void *b) { return bw_natcmp(bw_name(&BR[*(const int *)a].d), bw_name(&BR[*(const int *)b].d)); }
static void bw_refresh_view(void) {
    nBV = 0; for (int i = 0; i < nBR; i++) if (BR[i].d.group == bw_tab) BV[nBV++] = i;
    qsort(BV, (size_t)nBV, sizeof(int), bw_cmp_rows);
    bw_sel = nBV ? clampi(bw_sel, 0, nBV - 1) : 0; bw_top = clampi(bw_top, 0, nBV > LVIS ? nBV - LVIS : 0);
}
static void bw_rebuild(void) {
    nBR = 0;
    for (int i = 0; i < BW_SLOTS; i++) {
        if (!bw_slot_used(&BSV, i)) continue;
        BwRow *r = &BR[nBR++]; r->slot = i; bw_id(&BSV, i, r->id);
        for (char *c = r->id; *c; c++) if ((unsigned char)*c < 32 || (unsigned char)*c > 126) *c = '?';
        bw_describe(r->id, &r->d); r->val = bw_value(&BSV, i); r->eq = bw_equipped(&BSV, i);
        r->isnew = !bw_slot_used(&BOR, i); r->orig = r->isnew ? 0 : bw_value(&BOR, i);
    }
    bw_gen++; bw_refresh_view();
}
// 0 = bien; si no, escribe el motivo en out
static int bw_load(BwRef *r, char *out, size_t n) {
    bw_free();
    FILE *f = fopen(r->path, "rb"); if (!f) { snprintf(out, n, "%s", TR("No se pudo abrir el archivo de la partida.")); return -1; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 4096 || sz > (16L << 20)) { fclose(f); snprintf(out, n, "%s", TR("El archivo no tiene el tamano de un game_data.sav de BOTW.")); return -1; }
    bw_buf = (uint8_t *)malloc((size_t)sz); bw_orig = (uint8_t *)malloc((size_t)sz);
    if (!bw_buf || !bw_orig) { fclose(f); bw_free(); snprintf(out, n, "%s", TR("Sin memoria.")); return -1; }
    if (fread(bw_buf, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); bw_free(); snprintf(out, n, "%s", TR("No se pudo leer el archivo de la partida.")); return -1; }
    fclose(f); memcpy(bw_orig, bw_buf, (size_t)sz); bw_len = (size_t)sz;
    int pr = bw_parse(&BSV, bw_buf, bw_len);
    if (pr != BW_OK) { bw_free(); snprintf(out, n, "%s", TR("Formato no reconocido. Solo se admite game_data.sav de BOTW para Wii U.")); return -1; }
    bw_parse(&BOR, bw_orig, bw_len); bw_ref = r; bw_tab = 0; bw_sel = bw_top = 0; bw_rebuild();
    return 0;
}
static int bw_changes(void) {
    int n = 0; for (int i = 0; i < nBR; i++) if (BR[i].isnew || BR[i].val != BR[i].orig) n++;
    if (bw_rupees(&BSV) != bw_rupees(&BOR)) n++;
    return n;
}
static uint32_t bw_minval(const BwRow *r) { return (r->d.edit == BE_DUR || r->isnew) ? 1u : 0u; }
static void bw_setval(BwRow *r, int64_t v) {
    int64_t lo = bw_minval(r), hi = r->d.max; if (v < lo) v = lo; if (v > hi) v = hi;
    bw_set_value(&BSV, r->slot, (uint32_t)v); r->val = (uint32_t)v; bw_gen++;
}
// Acciones masivas. mode: 0 flechas/materiales/comida al maximo, 1 semillas y orbes al maximo, 2 durabilidad x2, 3 x10, 4 infinita.
static int bw_bulk(int mode) {
    int n = 0;
    for (int i = 0; i < nBR; i++) {
        BwRow *r = &BR[i]; if (r->d.edit == BE_NONE) continue;
        int64_t v = r->val, nv = v;
        if (mode == 0) { if (r->d.edit == BE_QTY && r->d.group != BG_KEY) nv = r->d.max; }
        else if (mode == 1) { if (r->d.edit == BE_QTY && r->d.group == BG_KEY) nv = r->d.max; }
        else if (r->d.edit == BE_DUR) nv = mode == 2 ? v * 2 : mode == 3 ? v * 10 : (int64_t)BW_DUR_INF;
        int64_t lo = bw_minval(r); if (nv < lo) nv = lo; if (nv > (int64_t)r->d.max) nv = r->d.max;
        if (nv != v) { bw_setval(r, nv); n++; }
    }
    return n;
}
static void bw_discard(void) { memcpy(bw_buf, bw_orig, bw_len); bw_rebuild(); }

// Guarda: 1) copia del original en la SD, 2) escribe, 3) vuelve a leer y compara. Si algo falla restaura el original.
static void bw_save(char *out, size_t n) {
    int changes = bw_changes();
    mkdir(APPDIR, 0777); mkdir(BW_BACKUP_DIR, 0777);
    time_t t = time(NULL); struct tm *tmv = localtime(&t); char ts[32] = "00000000-000000"; if (tmv) strftime(ts, sizeof ts, "%Y%m%d-%H%M%S", tmv);
    char bn[120], bp[300]; snprintf(bn, sizeof bn, "%s_%s_slot%d_game_data_%s.sav", bw_ref->region, bw_ref->acc, bw_ref->slot, ts);
    snprintf(bp, sizeof bp, "%s/%s", BW_BACKUP_DIR, bn);
    for (int i = 2; exists(bp) && i < 100; i++) {   // nunca se pisa una copia anterior
        snprintf(bn, sizeof bn, "%s_%s_slot%d_game_data_%s_%d.sav", bw_ref->region, bw_ref->acc, bw_ref->slot, ts, i);
        snprintf(bp, sizeof bp, "%s/%s", BW_BACKUP_DIR, bn);
    }
    FILE *f = fopen(bp, "wb"); bool ok = f && fwrite(bw_orig, 1, bw_len, f) == bw_len; if (f && fclose(f) != 0) ok = false;
    if (!ok) { remove(bp); snprintf(out, n, "%s", TR("No se pudo crear la copia de seguridad en la SD. No se cambio nada.")); return; }
    f = fopen(bw_ref->path, "wb"); ok = f && fwrite(bw_buf, 1, bw_len, f) == bw_len; if (f && fclose(f) != 0) ok = false;
    if (ok) {   // verificacion: se vuelve a leer lo escrito
        uint8_t *chk = (uint8_t *)malloc(bw_len); FILE *g = fopen(bw_ref->path, "rb");
        ok = chk && g && fread(chk, 1, bw_len, g) == bw_len && !memcmp(chk, bw_buf, bw_len);
        if (g) fclose(g); free(chk);
    }
    if (!ok) {
        FILE *g = fopen(bw_ref->path, "wb"); if (g) { fwrite(bw_orig, 1, bw_len, g); fclose(g); }
        snprintf(out, n, TR("Error al guardar. Se intento restaurar la partida original. Copia de seguridad: BOTW_Backup/%s"), bn); return;
    }
    memcpy(bw_orig, bw_buf, bw_len); bw_parse(&BOR, bw_orig, bw_len); bw_rebuild();
    snprintf(out, n, TR("Partida guardada (%d cambios). Copia de seguridad del original: BOTW_Backup/%s"), changes, bn);
}

// ---------------------------------------------------------------- pantallas
static int bw_sq_opt, bw_step_i, bw_q_sel, bw_q_top;
static const uint32_t BW_STEPS_QTY[4] = {1, 10, 50, 100}, BW_STEPS_DUR[4] = {10, 100, 1000, 10000};

static void extras_frame(uint32_t k) {
    header(TR("Extras"), TR("Herramientas adicionales"), true);
    for (int i = extop; i < EXTRAS_N && i < extop + 4; i++)
        if (opt_row(190, 118 + (i - extop) * 118, 900, 104, EXTRAS[i].icon, TR(EXTRAS[i].title), TR(EXTRAS[i].desc), i == exsel, 0)) { exsel = i; vk(K_A); }
    FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Abrir"), K_A, BS_PRI, true}};
    footer_bar(fb, 2, "");
    k |= vk_take();
    if (k & K_UP) exsel = sel_clamp(exsel - 1, EXTRAS_N); if (k & K_DOWN) exsel = sel_clamp(exsel + 1, EXTRAS_N);
    scroll(exsel, &extop, 4);
    if (k & K_B) st = S_MENU;
    else if (k & K_A) EXTRAS[exsel].open();
}
static void bw_open_entry(void) {
    if (!sys.mocha) { snprintf(msg, sizeof msg, "%s", TR("Esta funcion necesita Aroma + Mocha (Tiramisu/Stroopwafel).")); after = S_EXTRAS; st = S_MSG; return; }
    busy(TR("Buscando partidas de BOTW..."));
    bw_scan();
    if (!nBS) { snprintf(msg, sizeof msg, "%s", TR("No se encontraron partidas de BOTW (Zelda: Breath of the Wild) en el disco duro ni en la memoria interna.")); after = S_EXTRAS; st = S_MSG; return; }
    bssel = bstop = 0; st = S_BOTW_SEL;
}

static void bw_sel_frame(uint32_t k) {
    header(TR("Editor de BOTW"), TR("Elige la partida que quieres editar"), true);
    list_drag(140, 116, 1000, LVIS * LROW, nBS, LVIS, &bstop, &bssel);
    for (int i = bstop; i < nBS && i < bstop + LVIS; i++) {
        BwRef *r = &BS[i]; int y = 118 + (i - bstop) * LROW; bool s = i == bssel;
        if (row_card(140, y, 1000, 60, s)) bssel = i;
        char l[160], inf[200], when[32] = "", sz[32];
        snprintf(l, sizeof l, "BOTW %s   -   %s   -   %s %d", r->region, r->accname, TR("Ranura"), r->slot);
        struct tm *tmv = localtime(&r->mtime); if (tmv) strftime(when, sizeof when, "%Y-%m-%d %H:%M", tmv);
        fmt_size(r->size, sz, sizeof sz);
        snprintf(inf, sizeof inf, "%s   |   %s   |   %s", !strcmp(r->dev, "usb") ? TR("Disco duro (WFS)") : TR("Memoria interna (MLC)"), when, sz);
        tblock(l, 172, y + 2, 820, 30, 24, 12, false, s ? C_WHITE : C_TXT, 0, 1);
        tblock(inf, 172, y + 33, 820, 24, 19, 11, false, s ? C_SELDIM : C_DIM, 0, 1);
    }
    scrollbar(W - 40, 118, LVIS * LROW - 10, nBS, LVIS, bstop);
    FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Editar"), K_A, BS_PRI, nBS > 0}};
    footer_bar(fb, 2, TR("Cierra el juego antes de editar. Se guarda una copia de seguridad en la SD"));
    k |= vk_take();
    if (k & K_UP) bssel = sel_clamp(bssel - 1, nBS); if (k & K_DOWN) bssel = sel_clamp(bssel + 1, nBS);
    scroll(bssel, &bstop, LVIS);
    if (k & K_B) st = S_EXTRAS;
    else if ((k & K_A) && nBS) {
        busy(TR("Leyendo la partida..."));
        char e[200]; if (bw_load(&BS[bssel], e, sizeof e) == 0) st = S_BOTW_ED;
        else { snprintf(msg, sizeof msg, "%s", e); after = S_BOTW_SEL; st = S_MSG; }
    }
}

static void bw_value_text(const BwRow *r, char *o, size_t n, bool changed) {
    char a[24], b[24];
    if (r->d.edit == BE_NONE) { snprintf(o, n, "%s", TR("Solo lectura")); return; }
    bw_fmt(r->val, a, sizeof a);
    if (r->d.edit == BE_DUR && r->val >= BW_DUR_INF) snprintf(a, sizeof a, "%s", TR("Infinita"));
    if (changed) { bw_fmt(r->orig, b, sizeof b); snprintf(o, n, "%s  ->  %s", b, a); }
    else if (r->d.edit == BE_QTY) snprintf(o, n, "x %s", a);
    else snprintf(o, n, "%s", a);
}
static void bw_ed_frame(uint32_t k) {
    BwRef *rf = bw_ref; char sub[160];
    snprintf(sub, sizeof sub, "BOTW %s  -  %s  -  %s %d", rf->region, rf->accname, TR("Ranura"), rf->slot);
    header(TR("Editor de BOTW"), sub, true);
    // pestanas
    int tabw = (W - 48) / BG_N;
    for (int g = 0; g < BG_N; g++) {
        int x = 24 + g * tabw; bool on = g == bw_tab, pr = t_down(x, 106, tabw - 6, 38);
        rrect(x, 106, tabw - 6, 38, 14, on ? C_SEL : (pr ? C_PRESS : C_CARD2));
        tblock(TR(BW_GROUP_ES[g]), x + 6, 106, tabw - 18, 38, 20, 12, on, on ? C_WHITE : C_TXT, 1, 1);
        if (t_tap(x, 106, tabw - 6, 38) && !on) { bw_tab = g; bw_sel = bw_top = 0; bw_refresh_view(); }
    }
    // resumen
    char s1[120], s2[160], r1[24]; int lim = BW_GROUP_LIMIT[bw_tab], cnt = bw_group_count(&BSV, bw_tab);
    if (lim) snprintf(s1, sizeof s1, "%s: %d / %d", TR(BW_GROUP_ES[bw_tab]), cnt, lim); else snprintf(s1, sizeof s1, "%s: %d", TR(BW_GROUP_ES[bw_tab]), cnt);
    bw_fmt(bw_rupees(&BSV), r1, sizeof r1);
    int hq = bw_hearts_quarters(&BSV); char hs[16] = "-"; if (hq >= 0) { if (hq % 4 == 0) snprintf(hs, sizeof hs, "%d", hq / 4); else snprintf(hs, sizeof hs, "%.2f", hq / 4.0); }
    snprintf(s2, sizeof s2, "%s: %s     %s: %s", TR("Rupias"), r1, TR("Corazones"), hs);
    int ch = bw_changes();
    txt(F_S, s1, 36, 150, C_TXT, 0);
    if (ch) { char c[48]; snprintf(c, sizeof c, TR("Cambios sin guardar: %d"), ch); txt(F_S, c, W / 2 + 40, 150, C_WARN, 1); }
    txt(F_S, s2, W - 36, 150, C_DIM, 2);
    // lista
    list_drag(36, 180, 1190, LVIS * LROW, nBV, LVIS, &bw_top, &bw_sel);
    if (!nBV) { card(160, 260, 960, 140, 22, C_CARDBG); tblock(TR("No hay items en esta pestana. Pulsa X para agregar."), 190, 280, 900, 100, 28, 14, false, C_DIM, 1, 1); }
    for (int v = bw_top; v < nBV && v < bw_top + LVIS; v++) {
        BwRow *r = &BR[BV[v]]; int y = 180 + (v - bw_top) * LROW; bool s = v == bw_sel;
        if (row_card(36, y, 1190, 60, s)) { if (bw_sel == v) vk(K_A); else bw_sel = v; }
        Col tc = s ? C_WHITE : C_TXT, dc = s ? C_SELDIM : C_DIM;
        tblock(bw_name(&r->d), 64, y + 2, 600, 30, 24, 12, false, tc, 0, 1);
        char sb[160]; snprintf(sb, sizeof sb, "%s   -   %s", r->id, TR(BW_CAT_ES[r->d.cat])); tblock(sb, 64, y + 33, 600, 24, 18, 11, false, dc, 0, 1);
        int bx = 690;
        if (r->isnew) { const char *l = TR("Nuevo"); bw_badge(bx, y + 17, l, C_OK); bx += bw_badge_w(l); }
        if (r->eq) { const char *l = TR("Equipado"); bw_badge(bx, y + 17, l, s ? shade(C_SEL, 0.25f) : C_ACC); bx += bw_badge_w(l); }
        bool chg = !r->isnew && r->val != r->orig; char vt[64]; bw_value_text(r, vt, sizeof vt, chg);
        Col vc = r->d.edit == BE_NONE ? dc : (chg || r->isnew ? (s ? C_WHITE : C_OK) : tc);
        tblock(vt, 880, y + 2, 316, 56, 28, 13, r->d.edit != BE_NONE, vc, 2, 1);
    }
    scrollbar(W - 30, 180, LVIS * LROW - 10, nBV, LVIS, bw_top);
    bool can_edit = nBV && BR[BV[bw_sel]].d.edit != BE_NONE;
    FB fb[5] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Agregar"), K_X, BS_SEC, true}, {TR("Rapidas"), K_Y, BS_SEC, true},
                {TR("Editar"), K_A, BS_SEC, can_edit}, {TR("Guardar"), K_PLUS, ch ? BS_PRI : BS_SEC, true}};
    footer_bar(fb, 5, TR("Izquierda / derecha: cambiar de pestana"));
    k |= vk_take();
    if (k & K_UP) bw_sel = sel_clamp(bw_sel - 1, nBV); if (k & K_DOWN) bw_sel = sel_clamp(bw_sel + 1, nBV);
    if (k & K_LEFT) { bw_tab = (bw_tab + BG_N - 1) % BG_N; bw_sel = bw_top = 0; bw_refresh_view(); }
    if (k & K_RIGHT) { bw_tab = (bw_tab + 1) % BG_N; bw_sel = bw_top = 0; bw_refresh_view(); }
    scroll(bw_sel, &bw_top, LVIS);
    if (k & K_B) { if (bw_changes()) { bw_sq_opt = 2; st = S_BOTW_SAVEQ; } else { bw_free(); st = S_BOTW_SEL; } }
    else if ((k & K_A) && can_edit) { bw_step_i = 1; st = S_BOTW_VAL; }
    else if (k & K_X) { bw_add_enter(); st = S_BOTW_ADD; }
    else if (k & K_Y) { bw_q_sel = bw_q_top = 0; st = S_BOTW_QUICK; }
    else if (k & K_PLUS) {
        if (ch) { bw_sq_opt = 0; st = S_BOTW_SAVEQ; }
        else { snprintf(msg, sizeof msg, "%s", TR("No hay cambios que guardar.")); after = S_BOTW_ED; st = S_MSG; }
    }
}

// ---- editar un valor
static void bw_val_frame(uint32_t k) {
    BwRow *r = &BR[BV[bw_sel]]; bool dur = r->d.edit == BE_DUR; const uint32_t *steps = dur ? BW_STEPS_DUR : BW_STEPS_QTY; uint32_t step = steps[bw_step_i];
    header(TR("Editar item"), bw_name(&r->d), true);
    card(190, 124, 900, 440, 26, C_CARDBG);
    char t[96]; snprintf(t, sizeof t, "%s   -   %s", r->id, TR(BW_CAT_ES[r->d.cat])); tblock(t, 230, 140, 820, 30, 22, 12, false, C_DIM, 1, 1);
    tblock(dur ? TR("Durabilidad (puntos internos del juego)") : TR("Cantidad"), 230, 182, 820, 34, 26, 14, false, C_TXT, 1, 1);
    char vt[48]; bw_fmt(r->val, vt, sizeof vt); if (dur && r->val >= BW_DUR_INF) snprintf(vt, sizeof vt, "%s", TR("Infinita"));
    tblock(vt, 400, 236, 480, 110, 72, 30, true, r->val != r->orig ? C_OK : C_TXT, 1, 1);
    button(230, 246, 140, 90, "-", BS_SEC, true, false, K_LEFT);
    button(910, 246, 140, 90, "+", BS_SEC, true, false, K_RIGHT);
    char o1[24], o2[24], o3[24], l[160]; bw_fmt(r->orig, o1, sizeof o1); bw_fmt(step, o2, sizeof o2); bw_fmt(r->d.max, o3, sizeof o3);
    snprintf(l, sizeof l, TR("Original: %s     Paso: %s     Maximo: %s"), r->isnew ? "-" : o1, o2, o3);
    tblock(l, 230, 380, 820, 34, 24, 13, false, C_DIM, 1, 1);
    tblock(TR("Izquierda / derecha: restar / sumar el paso"), 230, 424, 820, 30, 22, 12, false, C_DIM, 1, 1);
    if (dur) tblock(TR("Infinita = 9.999.999 puntos: casi imposible de gastar"), 230, 462, 820, 30, 20, 11, false, C_DIM, 1, 1);
    char stl[40]; snprintf(stl, sizeof stl, TR("Paso: %u"), (unsigned)step);
    FB fb[5] = {{TR("Listo"), K_B, BS_PRI, true}, {stl, K_X, BS_SEC, true}, {TR("x 2"), K_Y, BS_SEC, true},
                {dur ? TR("Infinita") : TR("Maximo"), K_A, BS_SEC, true}, {TR("Original"), K_PLUS, BS_SEC, !r->isnew}};
    footer_bar(fb, 5, "");
    k |= vk_take();
    if (k & K_LEFT) bw_setval(r, (int64_t)r->val - step);
    if (k & K_RIGHT) bw_setval(r, (int64_t)r->val + step);
    if (k & K_X) bw_step_i = (bw_step_i + 1) % 4;
    if (k & K_Y) bw_setval(r, (int64_t)r->val * 2);
    if (k & K_A) bw_setval(r, dur ? (int64_t)BW_DUR_INF : (int64_t)r->d.max);
    if ((k & K_PLUS) && !r->isnew) bw_setval(r, r->orig);
    if (k & K_B) st = S_BOTW_ED;
}

// ---- acciones rapidas
static void bw_quick_frame(uint32_t k) {
    header(TR("Acciones rapidas"), TR("Se aplican a todo el inventario"), true);
    char rup[24], d5[200]; bw_fmt(bw_rupees(&BSV), rup, sizeof rup);
    snprintf(d5, sizeof d5, TR("Ahora: %s   |   Izquierda / derecha: -/+ 1.000   |   A: 999.999"), rup);
    const char *tt[7] = {TR("Flechas, materiales y comida al maximo"), TR("Semillas kolog y orbes al maximo"), TR("Durabilidad x 2"), TR("Durabilidad x 10"),
                         TR("Durabilidad infinita"), TR("Rupias"), TR("Descartar todos los cambios")};
    const char *dd[7] = {TR("Pone la cantidad en 999 en todos esos items"), TR("Semillas hasta 900 y orbes hasta 999"), TR("Armas, arcos y escudos"), TR("Armas, arcos y escudos"),
                         TR("Armas, arcos y escudos (9.999.999 puntos)"), d5, TR("Vuelve a los valores originales del archivo")};
    list_drag(140, 116, 1000, LVIS * LROW, 7, LVIS, &bw_q_top, &bw_q_sel);
    for (int i = bw_q_top; i < 7 && i < bw_q_top + LVIS; i++) {
        int y = 118 + (i - bw_q_top) * LROW; bool s = i == bw_q_sel;
        if (row_card(140, y, 1000, 60, s)) { if (bw_q_sel == i) vk(K_A); else bw_q_sel = i; }
        tblock(tt[i], 172, y + 2, 940, 30, 24, 12, false, s ? C_WHITE : (i == 6 ? C_DANGER : C_TXT), 0, 1);
        tblock(dd[i], 172, y + 33, 940, 24, 19, 11, false, s ? C_SELDIM : C_DIM, 0, 1);
    }
    scrollbar(W - 40, 118, LVIS * LROW - 10, 7, LVIS, bw_q_top);
    FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Aplicar"), K_A, BS_PRI, true}};
    footer_bar(fb, 2, "");
    k |= vk_take();
    if (k & K_UP) bw_q_sel = sel_clamp(bw_q_sel - 1, 7); if (k & K_DOWN) bw_q_sel = sel_clamp(bw_q_sel + 1, 7);
    scroll(bw_q_sel, &bw_q_top, LVIS);
    if (bw_q_sel == 5 && (k & (K_LEFT | K_RIGHT))) {
        int64_t v = (int64_t)bw_rupees(&BSV) + ((k & K_RIGHT) ? 1000 : -1000); if (v < 0) v = 0; if (v > BW_MAX_RUPEES) v = BW_MAX_RUPEES;
        bw_set_rupees(&BSV, (uint32_t)v);
    }
    if (k & K_B) st = S_BOTW_ED;
    else if (k & K_A) {
        if (bw_q_sel == 5) bw_set_rupees(&BSV, BW_MAX_RUPEES);
        else {
            int n = 0;
            if (bw_q_sel == 6) { bw_discard(); snprintf(msg, sizeof msg, "%s", TR("Cambios descartados.")); }
            else {
                n = bw_bulk(bw_q_sel);
                if (n) snprintf(msg, sizeof msg, TR("%d items modificados."), n); else snprintf(msg, sizeof msg, "%s", TR("Nada que cambiar."));
            }
            after = S_BOTW_QUICK; st = S_MSG;
        }
    }
}

// ---- agregar items
static int BA[BCAT_N], nBA, bw_asel, bw_atop, bw_asub = -1;          // BA: indices de BCAT; bw_asub: categoria (-1 = todas)
static int8_t BA_code[BCAT_N]; static uint32_t BA_gen[BCAT_N];        // estado cacheado de cada entrada (valido si BA_gen == bw_gen)
static char bw_note[200]; static uint32_t bw_note_t; static bool bw_note_bad;
static int bw_cmp_cat(const void *a, const void *b) { const BCatItem *x = &BCAT[*(const int *)a], *y = &BCAT[*(const int *)b]; return bw_natcmp(g_lang == LANG_EN ? x->en : x->es, g_lang == LANG_EN ? y->en : y->es); }
static uint32_t bw_default_value(const BwDesc *d) { return d->edit == BE_DUR ? BW_DUR_INF : (d->edit == BE_QTY ? d->max : 1u); }
static void bw_add_build(void) {
    nBA = 0;
    for (int i = 0; i < BCAT_N; i++) {
        if (BCAT[i].alias) continue;
        int cat = bw_classify(BCAT[i].id); if (BW_CAT_GROUP[cat] != bw_tab) continue;
        if (bw_asub >= 0 && cat != bw_asub) continue;
        BwDesc d; bw_describe(BCAT[i].id, &d); if (!bw_can_add_desc(&d)) continue;
        BA[nBA++] = i; BA_gen[i] = 0;
    }
    qsort(BA, (size_t)nBA, sizeof(int), bw_cmp_cat); bw_asel = bw_atop = 0;
}
static void bw_add_enter(void) { bw_asub = -1; bw_note[0] = 0; bw_add_build(); }
static void bw_add_next_sub(void) {   // categorias del grupo actual: todas -> cada una -> todas
    int c = bw_asub + 1; while (c < BC_N && BW_CAT_GROUP[c] != bw_tab) c++;
    bw_asub = c < BC_N ? c : -1; bw_add_build();
}
static int bw_add_code(int ci) {
    if (BA_gen[ci] != bw_gen) {
        BwDesc d; bw_describe(BCAT[ci].id, &d); uint32_t fv; BA_code[ci] = (int8_t)bw_check_add(&BSV, BCAT[ci].id, bw_default_value(&d), &fv); BA_gen[ci] = bw_gen;
    }
    return BA_code[ci];
}
static void bw_note_set(bool bad, const char *fmt, const char *a) { snprintf(bw_note, sizeof bw_note, fmt, a); bw_note_bad = bad; bw_note_t = SDL_GetTicks(); }
static void bw_add_frame(uint32_t k) {
    header(TR("Agregar item"), TR(BW_GROUP_ES[bw_tab]), true);
    char top[160]; snprintf(top, sizeof top, "%s  >  %s   (%d)", TR(BW_GROUP_ES[bw_tab]), bw_asub < 0 ? TR("Todas las categorias") : TR(BW_CAT_ES[bw_asub]), nBA);
    txt(F_S, top, 36, 112, C_TXT, 0);
    if (bw_note[0] && SDL_GetTicks() - bw_note_t < 3500) txt(F_S, bw_note, W - 36, 112, bw_note_bad ? C_BAD : C_OK, 2);
    list_drag(36, 146, 1190, LVIS * LROW, nBA, LVIS, &bw_atop, &bw_asel);
    if (!nBA) { card(160, 260, 960, 140, 22, C_CARDBG); tblock(TR("No hay items para agregar en esta categoria."), 190, 280, 900, 100, 28, 14, false, C_DIM, 1, 1); }
    for (int i = bw_atop; i < nBA && i < bw_atop + LVIS; i++) {
        int ci = BA[i], y = 148 + (i - bw_atop) * LROW; bool s = i == bw_asel; const BCatItem *c = &BCAT[ci];
        if (row_card(36, y, 1190, 60, s)) { if (bw_asel == i) vk(K_A); else bw_asel = i; }
        int code = bw_add_code(ci); bool ok = code == BW_OK;
        Col tc = s ? C_WHITE : (ok ? C_TXT : C_DIM), dc = s ? C_SELDIM : C_DIM;
        tblock(g_lang == LANG_EN ? c->en : c->es, 64, y + 2, 780, 30, 24, 12, false, tc, 0, 1);
        char sb[160]; snprintf(sb, sizeof sb, "%s   -   %s", c->id, TR(BW_CAT_ES[bw_classify(c->id)])); tblock(sb, 64, y + 33, 780, 24, 18, 11, false, dc, 0, 1);
        BwDesc d; bw_describe(c->id, &d); char st2[48];
        if (ok) { uint32_t dv = bw_default_value(&d); if (d.edit == BE_DUR) snprintf(st2, sizeof st2, "%s", TR("Infinita")); else if (d.edit == BE_QTY) snprintf(st2, sizeof st2, "x %u", (unsigned)dv); else st2[0] = 0; }
        else snprintf(st2, sizeof st2, "%s", code == BW_E_HAVE_QTY || code == BW_E_HAVE_UNIQUE ? TR("Ya lo tienes") : code == BW_E_LIMIT ? TR("Limite del juego") : TR("Inventario lleno"));
        tblock(st2, 880, y + 2, 316, 56, 26, 13, ok, s ? C_WHITE : (ok ? C_OK : C_DIM), 2, 1);
    }
    scrollbar(W - 30, 148, LVIS * LROW - 10, nBA, LVIS, bw_atop);
    FB fb[3] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Categoria"), K_Y, BS_SEC, true}, {TR("Agregar"), K_A, BS_PRI, nBA > 0}};
    footer_bar(fb, 3, TR("Izquierda / derecha: pagina anterior / siguiente"));
    k |= vk_take();
    if (k & K_UP) bw_asel = sel_clamp(bw_asel - 1, nBA); if (k & K_DOWN) bw_asel = sel_clamp(bw_asel + 1, nBA);
    if (k & K_LEFT) bw_asel = clampi(bw_asel - LVIS, 0, nBA ? nBA - 1 : 0);
    if (k & K_RIGHT) bw_asel = clampi(bw_asel + LVIS, 0, nBA ? nBA - 1 : 0);
    scroll(bw_asel, &bw_atop, LVIS);
    if (k & K_B) { bw_refresh_view(); st = S_BOTW_ED; }
    else if (k & K_Y) bw_add_next_sub();
    else if ((k & K_A) && nBA) {
        const BCatItem *c = &BCAT[BA[bw_asel]]; BwDesc d; bw_describe(c->id, &d); const char *nm = g_lang == LANG_EN ? c->en : c->es;
        int r = bw_add(&BSV, c->id, bw_default_value(&d));
        if (r >= 0) { bw_rebuild(); bw_note_set(false, TR("Agregado: %s"), nm); }
        else if (r == BW_E_HAVE_QTY || r == BW_E_HAVE_UNIQUE) bw_note_set(true, TR("%s: ya lo tienes (edita su cantidad)"), nm);
        else if (r == BW_E_LIMIT) bw_note_set(true, TR("%s: limite del juego alcanzado"), nm);
        else if (r == BW_E_FULL) bw_note_set(true, TR("%s: el inventario esta lleno"), nm);
        else bw_note_set(true, TR("%s: no se puede agregar"), nm);
    }
}

// ---- confirmar guardado
static void bw_saveq_frame(uint32_t k) {
    header(TR("Editor de BOTW"), TR("Cambios sin guardar"), true);
    card(190, 116, 900, 500, 26, C_CARDBG);
    char t[320]; snprintf(t, sizeof t, TR("Se guardaran %d cambios en la partida. Antes se hace una copia de seguridad del original en la SD (carpeta BOTW_Backup). El juego debe estar cerrado."), bw_changes());
    tblock(t, 240, 136, 800, 110, 26, 14, false, C_TXT, 1, 1);
    if (opt_row(240, 262, 800, 90, 6, TR("Guardar cambios"), TR("Escribe la partida y verifica lo escrito"), bw_sq_opt == 0, 0)) { bw_sq_opt = 0; vk(K_A); }
    if (opt_row(240, 364, 800, 90, 12, TR("Descartar cambios"), TR("Salir sin guardar nada"), bw_sq_opt == 1, 1)) { bw_sq_opt = 1; vk(K_A); }
    if (opt_row(240, 466, 800, 90, 14, TR("Seguir editando"), TR("Volver al inventario"), bw_sq_opt == 2, 2)) { bw_sq_opt = 2; vk(K_A); }
    FB fb[2] = {{TR("Seguir editando"), K_B, BS_SEC, true}, {TR("Aceptar"), K_A, BS_PRI, true}};
    footer_bar(fb, 2, "");
    k |= vk_take();
    if (k & K_UP) bw_sq_opt = (bw_sq_opt + 2) % 3; if (k & K_DOWN) bw_sq_opt = (bw_sq_opt + 1) % 3;
    if (k & K_B) st = S_BOTW_ED;
    else if (k & K_A) {
        if (bw_sq_opt == 2) st = S_BOTW_ED;
        else if (bw_sq_opt == 1) { bw_free(); st = S_BOTW_SEL; }
        else { busy(TR("Guardando la partida...")); bw_save(msg, sizeof msg); after = S_BOTW_ED; st = S_MSG; }
    }
}
