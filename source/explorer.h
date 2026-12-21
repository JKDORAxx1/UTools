#include "lang.h"
// ---------- explorador de archivos ----------
#define XMAX 3000
#define XPATH 768
enum { XM_LIST, XM_MENU, XM_DEL, XM_KEYS, XM_TEXT, XM_IMG, XM_MSG, XM_FTPM, XM_FTPF };
// Dos ventanas: la 0 es la SD y la 1 el USB exFAT. xdir, XE, etc. se refieren a la activa.
typedef struct { char dir[XPATH]; VEnt *e; int n, sel, top; } XPane;
static XPane XP[2]; static int xa; static bool xusb; static uint32_t xprobe;
#define xdir XP[xa].dir
#define XE XP[xa].e
#define xn XP[xa].n
#define xsel XP[xa].sel
#define xtop XP[xa].top
static int xm, xopt, xback;
// FTP: la segunda ventana pasa a ser el servidor remoto mientras haya conexion (el USB se oculta y vuelve al desconectar).
static bool xftp, xsym, xwant_srv; static int xtarget;          // xtarget: campo del formulario que edita el teclado (1..4), 0 = renombrar / carpeta nueva
static struct { char host[64], user[64], pass[64]; int port; } xcfg = {"", "", "", 21};
#define FTPCFG APPDIR "/ftp.cfg"
static char xclip[XPATH], xname[200], xmsg[160]; static bool xcut, xren, xshift;
static char *xtxt; static int xline[8000], xnl, xscroll; static SDL_Texture *ximg;

static void xjoin(char *o, const char *d, const char *n) { snprintf(o, XPATH, "%s%s%s", d, d[strlen(d) - 1] == '/' ? "" : "/", n); }
static int xcmp(const void *a, const void *b) { const VEnt *x = a, *y = b; return x->dir != y->dir ? y->dir - x->dir : strcasecmp(x->name, y->name); }
static void xsay(const char *s, int back) { snprintf(xmsg, sizeof xmsg, "%s", s); xback = back; xm = XM_MSG; }
static void xload(void) {
    xn = vf_list(xdir, XE, XMAX); xm = XM_LIST;
    if (xn < 0) { xn = 0; xsay(TR("No se pudo leer la carpeta."), XM_LIST); return; }
    qsort(XE, xn, sizeof *XE, xcmp); if (xsel >= xn) xsel = xn ? xn - 1 : 0;
}
static void xreload_all(void) { int act = xa; for (int p = xusb; p >= 0; p--) { xa = p; xload(); } xa = act; }
// Muestra u oculta la ventana del USB segun este conectado. Se revisa cada 2 segundos.
static void xcheck_usb(void) {
    if (xftp) return;
    uint32_t now = SDL_GetTicks(); if (xprobe && now - xprobe < 2000) return;
    xprobe = now ? now : 1;
    if (xusb && !vf_usb_alive()) { vf_usb_unmount(); xusb = false; xa = 0; if (xclip[0] == '0') xclip[0] = 0; }
    else if (!xusb && vf_usb_mount()) { xusb = true; int act = xa; xa = 1; strcpy(xdir, "0:/"); xsel = xtop = 0; xload(); xa = act; }
}

// ---------- FTP (cliente) ----------
static void xftp_load(void) {
    FILE *f = fopen(FTPCFG, "r"); if (!f) return; char l[200]; int i = 0;
    while (i < 4 && fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = 0;
        if (i == 0) snprintf(xcfg.host, sizeof xcfg.host, "%s", l); else if (i == 1) { int v = atoi(l); xcfg.port = v > 0 && v < 65536 ? v : 21; }
        else if (i == 2) snprintf(xcfg.user, sizeof xcfg.user, "%s", l); else snprintf(xcfg.pass, sizeof xcfg.pass, "%s", l);
        i++;
    }
    fclose(f);
}
static void xftp_save(void) { mkdir(APPDIR, 0777); FILE *f = fopen(FTPCFG, "w"); if (!f) return; fprintf(f, "%s\n%d\n%s\n%s\n", xcfg.host, xcfg.port, xcfg.user, xcfg.pass); fclose(f); }
static void xftp_disconnect(void) {
    ftpc_disconnect();
    if (xftp) { xftp = false; xusb = false; xa = 0; xprobe = 0; }
    if (!strncmp(xclip, "ftp:", 4)) xclip[0] = 0;
}
static void xftp_connect(void) {
    busy(TR("Conectando al servidor FTP..."));
    char err[160];
    if (!ftpc_connect(xcfg.host, xcfg.port, xcfg.user, xcfg.pass, err, sizeof err)) { xsay(err, XM_FTPF); return; }
    xftp_save();
    if (xusb && !xftp) vf_usb_unmount();
    if (xclip[0] == '0') xclip[0] = 0;
    xftp = true; xusb = true;
    xa = 1; strcpy(xdir, "ftp:/"); xsel = xtop = 0; xload();
}
// El teclado termino de editar un campo del formulario FTP.
static void xftp_field_done(void) {
    size_t l = strlen(xname);
    if (xtarget == 1) snprintf(xcfg.host, sizeof xcfg.host, "%s", xname);
    else if (xtarget == 2) { int v = atoi(xname); xcfg.port = v > 0 && v < 65536 ? v : 21; }
    else if (xtarget == 3) snprintf(xcfg.user, sizeof xcfg.user, "%s", xname);
    else snprintf(xcfg.pass, sizeof xcfg.pass, "%s", xname);
    (void)l; xopt = xtarget - 1; xtarget = 0; xm = XM_FTPF;
}
static void xopen_explorer(void) {
    vf_init(g_fsa); ftpc_disconnect(); xftp = false; xwant_srv = false; xtarget = 0; xsym = false; xftp_load();
    xusb = false; xprobe = 0; xclip[0] = 0; xopt = 0;
    for (xa = 1; xa >= 0; xa--) { if (!XE) XE = malloc(XMAX * sizeof *XE); xn = xsel = xtop = 0; }
    xa = 0; strcpy(xdir, "sd:/"); xload();
}
static void xfree_view(void) { free(xtxt); xtxt = NULL; if (ximg) SDL_DestroyTexture(ximg); ximg = NULL; }
static void xprogress(const char *name, uint64_t done) {
    static uint32_t last; if (SDL_GetTicks() - last < 150) return; last = SDL_GetTicks();
    SDL_Event ev; while (SDL_PollEvent(&ev)) {}
    header(TR("Copiando..."), name, false); card(240, 250, 800, 160, 24, C_CARDBG);
    char s[32], b[64]; fmt_size(done, s, sizeof s); snprintf(b, sizeof b, TR("%s copiados"), s); txt(F_L, b, W / 2, 300, C_TXT, 1);
    footer_bar(NULL, 0, TR("Manten B para cancelar. No quites la SD ni el USB")); SDL_RenderPresent(R);
}
// Copia archivo o carpeta a un destino que no existe. Un archivo a medias se borra.
static bool xcopy(const char *src, const char *dst, uint8_t *buf, uint64_t *done, int depth) {
    if (depth > 16 || user_cancel()) return false;
    if (vf_type(src) == 1) {
        if (!vf_mkdir(dst)) return false;
        VEnt *l = malloc(XMAX * sizeof *l); if (!l) return false;
        int n = vf_list(src, l, XMAX); bool ok = n >= 0 && n < XMAX;
        for (int i = 0; ok && i < n; i++) { char a[XPATH], b[XPATH]; xjoin(a, src, l[i].name); xjoin(b, dst, l[i].name); ok = xcopy(a, b, buf, done, depth + 1); }
        free(l); return ok;
    }
    VFile *in = vf_open(src, false); if (!in) return false;
    VFile *out = vf_open(dst, true); if (!out) { vf_close(in); return false; }
    int r = 0; bool ok = true;
    while (ok && (r = vf_read(in, buf, 1 << 18)) > 0) { ok = vf_write(out, buf, r) && !user_cancel(); *done += r; xprogress(src, *done); }
    ok = ok && r == 0; vf_close(in); ok = vf_close(out) && ok;
    if (!ok) vf_remove(dst);
    return ok;
}
static bool xdelete(const char *p, int depth) {
    if (depth > 16) return false;
    if (vf_type(p) == 1) {
        VEnt *l = malloc(XMAX * sizeof *l); if (!l) return false;
        int n; bool ok = true;
        while (ok && (n = vf_list(p, l, XMAX)) > 0) for (int i = 0; ok && i < n; i++) { char a[XPATH]; xjoin(a, p, l[i].name); ok = xdelete(a, depth + 1); }
        free(l); if (!ok) return false;
    }
    return vf_remove(p);
}
static void xpaste(void) {
    const char *n = strrchr(xclip, '/') + 1; char dst[XPATH], nm[300]; size_t len = strlen(xclip);
    if (!strncasecmp(xdir, xclip, len) && (xdir[len] == '/' || !xdir[len])) { xsay(TR("No se puede pegar una carpeta dentro de si misma."), XM_LIST); return; }
    xjoin(dst, xdir, n);
    if (xcut && !strcasecmp(dst, xclip)) { xclip[0] = 0; return; }
    const char *dot = vf_type(xclip) == 0 ? strrchr(n, '.') : NULL; int stem = dot ? (int)(dot - n) : (int)strlen(n);
    for (int i = 2; vf_type(dst) >= 0 && i < 100; i++) { snprintf(nm, sizeof nm, "%.*s (%d)%s", stem, n, i, dot ? dot : ""); xjoin(dst, xdir, nm); }
    if (vf_type(dst) >= 0) { xsay(TR("Ya existe un archivo con ese nombre."), XM_LIST); return; }
    bool same = xclip[0] == xdir[0], ok;
    if (xcut && same) ok = vf_rename(xclip, dst);
    else {
        uint8_t *buf = memalign(0x40, 1 << 18); uint64_t done = 0; if (!buf) { xsay(TR("Sin memoria."), XM_LIST); return; }
        ok = xcopy(xclip, dst, buf, &done, 0); free(buf);
        if (ok && xcut) ok = xdelete(xclip, 0);      // el original solo se borra si la copia termino bien
        while (read_hold() & K_B) SDL_Delay(20);
    }
    if (ok && xcut) xclip[0] = 0;
    xreload_all(); xsay(ok ? TR("Listo.") : TR("No se completo (cancelado, sin espacio o error de lectura/escritura)."), XM_LIST);
}
static bool xext(const char *n, const char *list) { const char *d = strrchr(n, '.'); if (!d) return false; char e[16]; snprintf(e, sizeof e, " %s ", d + 1); for (char *c = e; *c; c++) *c = tolower((unsigned char)*c); return strstr(list, e) != NULL; }
static void xview(void) {
    char p[XPATH]; xjoin(p, xdir, XE[xsel].name); bool img = xext(p, " png jpg jpeg bmp gif tga ");
    if (!img && !xext(p, " txt ini cfg conf xml json log md csv lua py c h sh bat ")) { xsay(TR("Solo se pueden abrir imagenes y textos."), XM_LIST); return; }
    size_t cap = img ? 16 << 20 : 256 << 10;
    if (img && XE[xsel].size > cap) { xsay(TR("La imagen es demasiado grande (maximo 16 MB)."), XM_LIST); return; }
    xfree_view(); xtxt = malloc(cap + 1); VFile *f = xtxt ? vf_open(p, false) : NULL;
    if (!f) { xsay(TR("No se pudo abrir el archivo."), XM_LIST); return; }
    size_t len = 0; int r; while (len < cap && (r = vf_read(f, xtxt + len, cap - len > 65536 ? 65536 : (int)(cap - len))) > 0) len += r;
    vf_close(f); xtxt[len] = 0;
    if (img) {
        SDL_Surface *s = IMG_Load_RW(SDL_RWFromConstMem(xtxt, len), 1);
        if (s) { ximg = SDL_CreateTextureFromSurface(R, s); SDL_FreeSurface(s); }
        if (!ximg) { xsay(TR("No se pudo mostrar la imagen."), XM_LIST); return; }
        xm = XM_IMG; return;
    }
    // se corta en lineas de hasta 90 bytes
    xnl = 1; xline[0] = 0; xscroll = 0;
    for (size_t i = 0, c = 0; i < len && xnl < 8000; i++) {
        bool nl = xtxt[i] == '\n', wrap = c >= 90 && ((unsigned char)xtxt[i] & 0xC0) != 0x80;
        if (nl) xtxt[i] = 0;
        if (nl) { xline[xnl++] = i + 1; c = 0; } else if (wrap) { xline[xnl++] = i; c = 1; } else c++;
    }
    xm = XM_TEXT;
}
static void xname_done(void) {
    size_t l = strlen(xname); while (l && (xname[l - 1] == ' ' || xname[l - 1] == '.')) xname[--l] = 0;
    if (!l) return;
    char a[XPATH], b[XPATH]; xjoin(b, xdir, xname);
    if (xren) xjoin(a, xdir, XE[xsel].name);
    bool same = xren && !strcasecmp(a, b);
    if (!same && vf_type(b) >= 0) { xsay(TR("Ya existe algo con ese nombre."), XM_LIST); return; }
    bool ok = xren ? vf_rename(a, b) : vf_mkdir(b);
    xreload_all(); if (!ok) xsay(TR("No se pudo completar."), XM_LIST);
}
// Devuelve true al salir del explorador.
static bool explorer_frame(uint32_t k) {
    static const char *KEYS = "1234567890qwertyuiopasdfghjkl-zxcvbnm_. ()", *KEYS2 = "!@#$%^&*()-_=+[]{};:'\",.<>/?\\|~`";
    const char *KS = xsym ? KEYS2 : KEYS;
    if (xm == XM_LIST) xcheck_usb();
    header(TR("Explorador de archivos"), xdir, true);
    FB fb[6]; int nf = 0; const char *hint = "";
    #define BTN(l, key, st) fb[nf++] = (FB){l, key, st, true}
    if (xm == XM_LIST) {
        int np = xusb ? 2 : 1, w = xusb ? 600 : 1180;
        for (int p = 0; p < np; p++) if (t_down(30 + p * 620, 112, w, 514)) xa = p;
        int act = xa;
        for (int p = 0; p < np; p++) {
            xa = p; int x = 30 + p * 620; bool on = p == act;
            char lb[100]; if (p && xftp) snprintf(lb, sizeof lb, "FTP: %s", ftpc_host()); else snprintf(lb, sizeof lb, "%s", p ? "USB exFAT" : TR("Tarjeta SD"));
            txt(F_XS, lb, x + 6, 106, on ? C_ACC : C_DIM, 0);
            if (on) list_drag(x, 132, w, 7 * 70, xn, 7, &xtop, &xsel);
            if (!xn) txt(F_M, TR("Carpeta vacia"), x + w / 2, 260, C_DIM, 1);
            for (int i = xtop; i < xn && i < xtop + 7; i++) {
                int y = 132 + (i - xtop) * 70; bool s2 = on && i == xsel; char sz[32] = "Carpeta";
                if (row_card(x, y, w, 62, s2)) { if (s2) vk(K_A); xsel = i; act = p; }
                if (!XE[i].dir) fmt_size(XE[i].size, sz, sizeof sz);
                tblock(XE[i].name, x + 18, y + 3, w - 150, 56, 22, 12, XE[i].dir, s2 ? C_WHITE : C_TXT, 0, 1);
                txt(F_XS, sz, x + w - 18, y + 20, s2 ? C_WHITE : C_DIM, 2);
            }
        }
        xa = act;
        BTN(xa ? TR("Atras") : (strlen(xdir) > 4 ? TR("Atras") : TR("Salir")), K_B, BS_SEC); BTN(TR("Opciones"), K_X, BS_SEC); if (xclip[0]) BTN(TR("Pegar"), K_PLUS, BS_SEC); BTN("FTP", K_Y, BS_SEC); BTN(TR("Abrir"), K_A, BS_PRI);
        hint = xclip[0] ? (xcut ? TR("Ve a la carpeta destino y pulsa + para mover") : TR("Ve a la carpeta destino y pulsa + para pegar")) : (xusb ? TR("Izquierda / derecha: cambiar de ventana") : TR("Conecta un USB exFAT o pulsa Y para usar FTP"));
    } else if (xm == XM_MENU) {
        const char *o[5] = {TR("Copiar"), TR("Mover"), TR("Renombrar"), TR("Borrar"), TR("Nueva carpeta")};
        for (int i = 0; i < 5; i++) if (button(390, 130 + i * 92, 500, 66, o[i], i == 3 ? BS_DANGER : BS_PRI, i == 4 || xn > 0, i == xopt, 0)) { xopt = i; vk(K_A); }
        BTN(TR("Volver"), K_B, BS_SEC); BTN(TR("Aceptar"), K_A, BS_PRI); hint = xn ? XE[xsel].name : "";
    } else if (xm == XM_DEL) {
        card(190, 180, 900, 320, 26, C_CARDBG);
        tblock(XE[xsel].name, 230, 200, 820, 60, 28, 13, true, C_TXT, 1, 1); txt(F_S, TR("Se borrara para siempre."), W / 2, 280, C_DIM, 1);
        if (button(240, 330, 800, 62, TR("Borrar"), BS_DANGER, true, xopt == 0, 0)) { xopt = 0; vk(K_A); }
        if (button(240, 412, 800, 62, TR("Cancelar"), BS_SEC, true, xopt == 1, 0)) { xopt = 1; vk(K_A); }
        BTN(TR("Volver"), K_B, BS_SEC); BTN(TR("Aceptar"), K_A, BS_PRI);
    } else if (xm == XM_KEYS) {
        card(140, 118, 1000, 70, 18, C_CARDBG); tblock(xname, 170, 120, 940, 66, 30, 14, false, C_TXT, 0, 1);
        int n = (int)strlen(KS), total = n + 5;
        for (int i = 0; i < total; i++) {
            char l[16]; const char *sp[5] = {TR("Mayus"), xsym ? "Abc" : TR("Simb"), TR("Borrar"), TR("Cancelar"), TR("Listo")};
            if (i < n) { if (KS[i] == ' ') snprintf(l, sizeof l, TR("esp")); else snprintf(l, sizeof l, "%c", xshift ? toupper((unsigned char)KS[i]) : KS[i]); }
            else snprintf(l, sizeof l, "%s", sp[i - n]);
            int x = i < n ? 145 + (i % 10) * 100 : 145 + (i - n) * 200, y = i < n ? 206 + (i / 10) * 68 : 550, w = i < n ? 90 : 185;
            if (button(x, y, w, 56, l, i == n + 4 ? BS_PRI : BS_SEC, true, i == xopt, 0)) { xopt = i; vk(K_A); }
        }
        BTN(TR("Borrar letra"), K_B, BS_SEC); BTN(TR("Pulsar"), K_A, BS_PRI); BTN(TR("Listo"), K_PLUS, BS_PRI);
    } else if (xm == XM_TEXT) {
        card(40, 110, 1200, 516, 18, C_CARDBG);
        for (int i = xscroll; i < xnl && i < xscroll + 18; i++) {
            char l[100]; int end = i + 1 < xnl ? xline[i + 1] : xline[i] + 90, m = end - xline[i]; if (m > 99) m = 99;
            snprintf(l, sizeof l, "%.*s", m, xtxt + xline[i]); for (char *c = l; *c; c++) if ((unsigned char)*c < 32) *c = ' ';
            if (*l) txt(F_XS, l, 60, 118 + (i - xscroll) * 27, C_TXT, 0);
        }
        BTN(TR("Volver"), K_B, BS_SEC); hint = TR("Arriba/abajo: desplazar. Izquierda/derecha: pagina");
    } else if (xm == XM_IMG) {
        int iw, ih; SDL_QueryTexture(ximg, NULL, NULL, &iw, &ih); float z = 1200.0f / iw; if (516.0f / ih < z) z = 516.0f / ih; if (z > 1) z = 1;
        SDL_Rect d = {(W - (int)(iw * z)) / 2, 110 + (516 - (int)(ih * z)) / 2, (int)(iw * z), (int)(ih * z)}; SDL_RenderCopy(R, ximg, NULL, &d);
        BTN(TR("Volver"), K_B, BS_SEC);
    } else if (xm == XM_FTPM) {
        char l0[120]; if (xftp) snprintf(l0, sizeof l0, TR("Desconectar de %s"), ftpc_host()); else snprintf(l0, sizeof l0, TR("Conectar a un servidor FTP"));
        const char *o[2] = {l0, TR("Iniciar servidor FTP en la consola")};
        const char *d[2] = {xftp ? TR("Cierra la conexion y vuelve el USB") : TR("Ve y copia los archivos de otro equipo en la segunda ventana"), TR("Para ver la SD y el USB de la consola desde un PC o movil")};
        for (int i = 0; i < 2; i++) {
            if (button(290, 170 + i * 150, 700, 76, o[i], BS_PRI, true, i == xopt, 0)) { xopt = i; vk(K_A); }
            txt(F_XS, d[i], W / 2, 252 + i * 150, C_DIM, 1);
        }
        BTN(TR("Volver"), K_B, BS_SEC); BTN(TR("Aceptar"), K_A, BS_PRI); hint = TR("El cliente usa la segunda ventana. El servidor abre su propia pantalla");
    } else if (xm == XM_FTPF) {
        static const char *lb[4] = {"Servidor", "Puerto", "Usuario", "Contrasena"};
        for (int i = 0; i < 4; i++) {
            char v[100], t[200];
            if (i == 0) snprintf(v, sizeof v, "%s", xcfg.host[0] ? xcfg.host : TR("(sin definir)"));
            else if (i == 1) snprintf(v, sizeof v, "%d", xcfg.port);
            else if (i == 2) snprintf(v, sizeof v, "%s", xcfg.user[0] ? xcfg.user : "anonymous");
            else { size_t n = strlen(xcfg.pass); if (n > 30) n = 30; for (size_t q = 0; q < n; q++) v[q] = '*'; v[n] = 0; if (!n) snprintf(v, sizeof v, TR("(vacia)")); }
            snprintf(t, sizeof t, "%s:  %s", lb[i], v);
            if (button(240, 126 + i * 82, 800, 66, t, BS_SEC, true, i == xopt, 0)) { xopt = i; vk(K_A); }
        }
        if (button(240, 126 + 4 * 82, 800, 66, TR("Conectar"), BS_PRI, xcfg.host[0] != 0, xopt == 4, 0)) { xopt = 4; vk(K_A); }
        BTN(TR("Volver"), K_B, BS_SEC); BTN(TR("Aceptar"), K_A, BS_PRI); hint = TR("Elige un campo para editarlo. Usuario vacio = anonymous. Se guarda en la SD");
    } else {
        card(240, 220, 800, 220, 24, C_CARDBG); tblock(xmsg, 280, 250, 720, 160, 28, 14, false, C_TXT, 1, 1); BTN(TR("Continuar"), K_A, BS_PRI);
    }
    #undef BTN
    footer_bar(fb, nf, hint); k |= vk_take();
    int step = (k & K_UP) ? -1 : (k & K_DOWN) ? 1 : 0;
    switch (xm) {
    case XM_LIST:
        if (step && xn) xsel = sel_clamp(xsel + step, xn);
        if (xusb && (k & (K_LEFT | K_RIGHT))) xa = (k & K_RIGHT) ? 1 : 0;
        scroll(xsel, &xtop, 7);
        if (k & K_B) {
            char *s = strrchr(xdir, '/'), *root = strchr(xdir, '/');
            if (!root[1]) { if (xa) { xa = 0; break; } xftp_disconnect(); vf_usb_unmount(); return true; }
            if (s == root) s[1] = 0; else *s = 0;
            xsel = xtop = 0; xload();
        } else if (k & K_X) { xm = XM_MENU; xopt = xn ? 0 : 4; }
        else if (k & K_Y) { xm = XM_FTPM; xopt = 0; }
        else if ((k & K_PLUS) && xclip[0]) xpaste();
        else if ((k & K_A) && xn) {
            if (XE[xsel].dir) { char p[XPATH]; xjoin(p, xdir, XE[xsel].name); snprintf(xdir, sizeof xdir, "%s", p); xsel = xtop = 0; xload(); }
            else xview();
        }
        break;
    case XM_MENU:
        if (step) xopt = xn ? (xopt + step + 5) % 5 : 4;
        if (k & K_B) xm = XM_LIST;
        else if (k & K_A) {
            if (xopt < 2) { xjoin(xclip, xdir, XE[xsel].name); xcut = xopt == 1; xm = XM_LIST; }
            else if (xopt == 3) { xm = XM_DEL; xopt = 1; }
            else { xren = xopt == 2; snprintf(xname, sizeof xname, "%s", xren ? XE[xsel].name : ""); xshift = false; xopt = 10; xm = XM_KEYS; }
        }
        break;
    case XM_DEL:
        if (step) xopt = !xopt;
        if ((k & K_B) || ((k & K_A) && xopt == 1)) xm = XM_LIST;
        else if (k & K_A) {
            char p[XPATH]; xjoin(p, xdir, XE[xsel].name); bool ok = xdelete(p, 0);
            if (!strcmp(p, xclip)) xclip[0] = 0;
            xreload_all(); if (!ok) xsay(TR("No se pudo borrar todo."), XM_LIST);
        }
        break;
    case XM_KEYS: {
        int n = (int)strlen(KS), len = (int)strlen(xname);
        if (step) xopt = (xopt + step * 10 + n + 5) % (n + 5);
        if (k & (K_LEFT | K_RIGHT)) xopt = (xopt + ((k & K_RIGHT) ? 1 : n + 4)) % (n + 5);
        bool del = k & K_B, done = k & K_PLUS;
        if (k & K_A) {
            if (xopt < n) { if (len < 120) { xname[len] = xshift ? toupper((unsigned char)KS[xopt]) : KS[xopt]; xname[len + 1] = 0; } }
            else if (xopt == n) xshift = !xshift;
            else if (xopt == n + 1) { xsym = !xsym; xopt = (int)strlen(xsym ? KEYS2 : KEYS) + 1; }
            else if (xopt == n + 2) del = true;
            else if (xopt == n + 3) { if (xtarget) { xopt = xtarget - 1; xtarget = 0; xm = XM_FTPF; } else xm = XM_LIST; }
            else done = true;
        }
        if (del) { while (len && ((unsigned char)xname[len - 1] & 0xC0) == 0x80) len--; if (len) len--; xname[len] = 0; }
        if (done) { if (xtarget) xftp_field_done(); else { xm = XM_LIST; xname_done(); } }
    } break;
    case XM_TEXT:
        xscroll += step * 3 + ((k & K_RIGHT) ? 17 : 0) - ((k & K_LEFT) ? 17 : 0);
        if (xscroll > xnl - 18) xscroll = xnl - 18;
        if (xscroll < 0) xscroll = 0;
        /* fallthrough */
    case XM_IMG:
        if (k & K_B) { xfree_view(); xm = XM_LIST; }
        break;
    case XM_FTPM:
        if (step) xopt = !xopt;
        if (k & K_B) xm = XM_LIST;
        else if (k & K_A) {
            if (xopt == 0) { if (xftp) { xftp_disconnect(); xm = XM_LIST; } else { xm = XM_FTPF; xopt = 0; } }
            else { xftp_disconnect(); vf_usb_unmount(); xusb = false; xwant_srv = true; return true; }
        }
        break;
    case XM_FTPF:
        if (step) xopt = (xopt + step + 5) % 5;
        if (k & K_B) { xm = XM_FTPM; xopt = 0; }
        else if (k & K_A) {
            if (xopt < 4) {
                xtarget = xopt + 1;
                if (xopt == 1) snprintf(xname, sizeof xname, "%d", xcfg.port); else snprintf(xname, sizeof xname, "%s", xopt == 0 ? xcfg.host : xopt == 2 ? xcfg.user : xcfg.pass);
                xshift = false; xsym = false; xopt = 10; xm = XM_KEYS;
            } else if (xcfg.host[0]) xftp_connect();
        }
        break;
default:
        if (k & (K_A | K_B)) xm = xback;
    }
    return false;
}

#undef xdir
#undef XE
#undef xn
#undef xsel
#undef xtop
