// Prueba del motor en C (source/botw_save.h) contra la referencia en JavaScript.
// Uso: tests/run_botw_tests.sh
#include <stdio.h>
#include "../source/botw_save.h"
static const char *CATN[] = {"sword","lsword","spear","bow","shield","arrow","armor","dish","elixir","fruit","mushroom","plant","meat","fish","insect","ore","monster","material","wood","seed","orb","key"};
static const char *GRPN[] = {"weapons","bows","shields","arrows","materials","food","armor","key"};
static const char *EDN[] = {"none","qty","dur"};
static uint8_t *load(const char *p, size_t *n) { FILE *f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); fseek(f, 0, SEEK_SET); uint8_t *b = malloc(*n); if (fread(b, 1, *n, f) != *n) { fclose(f); free(b); return NULL; } fclose(f); return b; }
static void dump_items(const BwSave *s, const char *path) {
    FILE *o = fopen(path, "w");
    for (int i = 0; i < BW_SLOTS; i++) if (bw_slot_used(s, i)) { char id[65]; bw_id(s, i, id); fprintf(o, "%d\t%s\t%u\t%d\n", i, id, bw_value(s, i), bw_equipped(s, i) ? 1 : 0); }
    fclose(o);
}
int main(int argc, char **argv) {
    const char *d = argc > 1 ? argv[1] : "/tmp/bt"; char p[256]; size_t n;
    snprintf(p, sizeof p, "%s/synth.sav", d); uint8_t *buf = load(p, &n); if (!buf) { puts("no se pudo leer synth.sav"); return 2; }
    BwSave s; int r = bw_parse(&s, buf, n); if (r != BW_OK) { printf("parse = %d\n", r); return 2; }
    snprintf(p, sizeof p, "%s/c_items0.tsv", d); dump_items(&s, p);
    // describe de todos los ids
    snprintf(p, sizeof p, "%s/describe.tsv", d); FILE *f = fopen(p, "r"); snprintf(p, sizeof p, "%s/c_describe.tsv", d); FILE *o = fopen(p, "w");
    char line[512]; while (fgets(line, sizeof line, f)) { char *t = strchr(line, '\t'); if (t) *t = 0; BwDesc dd; bw_describe(line, &dd);
        fprintf(o, "%s\t%s\t%s\t%s\t%u\t%s\t%s\t%d\t", line, CATN[dd.cat], GRPN[dd.group], EDN[dd.edit], dd.max, dd.es, dd.en, dd.known ? 1 : 0);
        if (dd.armorPart < 0) fputs("-\n", o); else fprintf(o, "%s\n", dd.armorPart == 0 ? "Head" : dd.armorPart == 1 ? "Upper" : "Lower"); }
    fclose(f); fclose(o);
    // operaciones
    snprintf(p, sizeof p, "%s/ops.txt", d); f = fopen(p, "r"); snprintf(p, sizeof p, "%s/c_ops_result.txt", d); o = fopen(p, "w");
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0; char t[16] = "", a[80] = "", b[32] = ""; sscanf(line, "%15s %79s %31s", t, a, b);
        if (!strcmp(t, "set")) fprintf(o, "%s -> %s\n", line, bw_set_value(&s, atoi(a), (uint32_t)strtoul(b, NULL, 10)) ? "ok" : "err");
        else if (!strcmp(t, "rupees")) fprintf(o, "%s -> %s\n", line, bw_set_rupees(&s, (uint32_t)strtoul(a, NULL, 10)) ? "ok" : "err");
        else { int before = bw_next_free(&s); int rr = bw_add(&s, a, (uint32_t)strtoul(b, NULL, 10)); if (rr >= 0) fprintf(o, "%s -> slot %d\n", line, before); else fprintf(o, "%s -> %d\n", line, rr); }
    }
    fclose(f); fclose(o);
    snprintf(p, sizeof p, "%s/c_items1.tsv", d); dump_items(&s, p);
    snprintf(p, sizeof p, "%s/c_out.sav", d); o = fopen(p, "wb"); fwrite(s.buf, 1, s.len, o); fclose(o);
    free(buf); return 0;
}
