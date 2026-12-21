#define _GNU_SOURCE
// FTP para UTools. Cliente y servidor sobre sockets (sin TLS). Ver ftp.h.
#include "ftp.h"
#include "lang.h"
#include <SDL2/SDL.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <ctype.h>

#ifdef MSG_NOSIGNAL
#define SENDF MSG_NOSIGNAL
#else
#define SENDF 0
#endif
#define IOBUF 65536

// =====================================================================================================================
// utilidades de red
// =====================================================================================================================
static int nwait(int fd, int wr, int ms) {
    fd_set s; FD_ZERO(&s); FD_SET(fd, &s);
    struct timeval tv; tv.tv_sec = ms / 1000; tv.tv_usec = (ms % 1000) * 1000;
    return select(fd + 1, wr ? NULL : &s, wr ? &s : NULL, NULL, &tv);
}
static int wouldblock(int e) { return e == EWOULDBLOCK || e == EAGAIN || e == EINTR; }
static void nonblock(int fd) { int fl = fcntl(fd, F_GETFL, 0); if (fl < 0) fl = 0; fcntl(fd, F_SETFL, fl | O_NONBLOCK); }
static void ntune(int fd) {
#ifdef SO_WINSCALE
    int one = 1; setsockopt(fd, SOL_SOCKET, SO_WINSCALE, &one, sizeof one);
#endif
    static const int sz[2] = {0x20000, 0x10000};
    for (int i = 0; i < 2; i++) if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &sz[i], sizeof(int)) == 0) break;
    for (int i = 0; i < 2; i++) if (setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &sz[i], sizeof(int)) == 0) break;
}
static int nresolve(const char *host, struct in_addr *out) {
    in_addr_t n = inet_addr(host);
    if (n != (in_addr_t)-1) { out->s_addr = n; return 0; }
    struct hostent *h = gethostbyname(host);
    if (!h || h->h_addrtype != AF_INET || !h->h_addr_list || !h->h_addr_list[0]) return -1;
    memcpy(out, h->h_addr_list[0], sizeof *out);
    return 0;
}
static int nconnect1(const struct in_addr *ip, int port, int timeout_ms, int tune) {
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (fd < 0) return -1;
    nonblock(fd); if (tune) ntune(fd);
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr = *ip;
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) {
        if (errno != EINPROGRESS && !wouldblock(errno) && errno != EALREADY && errno != EISCONN) { close(fd); return -1; }
        if (errno != EISCONN) for (int waited = 0;;) {
            int r = nwait(fd, 1, 100);
            if (r > 0) {
                int err = 0; socklen_t l = sizeof err;
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &l) != 0 || !err) break;
                if (connect(fd, (struct sockaddr *)&a, sizeof a) == 0 || errno == EISCONN) break;
                if (!(errno == EINPROGRESS || errno == EALREADY || wouldblock(errno))) { close(fd); return -1; }
                SDL_Delay(20);
            } else if (r < 0) { close(fd); return -1; }
            if ((waited += 100) >= timeout_ms) { close(fd); return -1; }
        }
    }
    return fd;
}
static int nconnect(const struct in_addr *ip, int port, int timeout_ms) {
    int fd = nconnect1(ip, port, timeout_ms, 1);
    return fd >= 0 ? fd : nconnect1(ip, port, timeout_ms, 0);
}
// envia todo con tiempo limite. 0 = ok
static int nsend(int fd, const char *p, int n, int timeout_ms, volatile int *abort) {
    int off = 0, idle = 0;
    while (off < n) {
        if (abort && *abort) return -2;
        int r = (int)send(fd, p + off, n - off, SENDF);
        if (r > 0) { off += r; idle = 0; continue; }
        if (r < 0 && (wouldblock(errno) || errno == ENOBUFS)) {
            int w = nwait(fd, 1, 100); if (w < 0) return -1;
            if (w == 0 && (idle += 100) > timeout_ms) return -3;
            continue;
        }
        return -1;
    }
    return 0;
}
// recibe algo: >0 bytes, 0 fin de conexion, -1 error, -3 tiempo agotado, -2 abortado
static int nrecv(int fd, void *b, int n, int timeout_ms, volatile int *abort) {
    for (int idle = 0;;) {
        if (abort && *abort) return -2;
        int r = (int)recv(fd, b, n, 0);
        if (r >= 0) return r;
        if (!wouldblock(errno)) return -1;
        int w = nwait(fd, 0, 100); if (w < 0) return -1;
        if (w == 0 && (idle += 100) > timeout_ms) return -3;
    }
}
void ftp_local_ip(char *out, int n) {
    out[0] = 0;
    int fd = socket(AF_INET, SOCK_DGRAM, 0); if (fd < 0) return;
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = inet_addr("8.8.8.8");
    if (connect(fd, (struct sockaddr *)&a, sizeof a) == 0) {      // UDP: no se envia nada, solo se elige la interfaz
        struct sockaddr_in l; socklen_t ll = sizeof l;
        if (getsockname(fd, (struct sockaddr *)&l, &ll) == 0 && l.sin_addr.s_addr) snprintf(out, n, "%s", inet_ntoa(l.sin_addr));
    }
    close(fd);
}

// ---------- canal de control (lectura por lineas) ----------
typedef struct { int fd; char buf[2048]; int len; } Ctl;
static int ctl_getline(Ctl *c, char *line, int cap, int timeout_ms, volatile int *abort) {
    for (int idle = 0;;) {
        char *nl = memchr(c->buf, '\n', c->len);
        if (nl || c->len >= (int)sizeof c->buf) {
            int l = nl ? (int)(nl - c->buf) + 1 : c->len, k = l;
            while (k > 0 && (c->buf[k - 1] == '\n' || c->buf[k - 1] == '\r')) k--;
            if (k >= cap) k = cap - 1;
            memcpy(line, c->buf, k); line[k] = 0;
            memmove(c->buf, c->buf + l, c->len - l); c->len -= l; return 0;
        }
        if (abort && *abort) return -2;
        int r = (int)recv(c->fd, c->buf + c->len, (int)sizeof c->buf - c->len, 0);
        if (r > 0) { c->len += r; idle = 0; continue; }
        if (r == 0) return -1;
        if (!wouldblock(errno)) return -1;
        int w = nwait(c->fd, 0, 100); if (w < 0) return -1;
        if (w == 0 && (idle += 100) > timeout_ms) return -3;
    }
}
// Lee una respuesta (con varias lineas si hace falta). Devuelve el codigo o <0 si falla. msg = ultima linea sin el codigo.
static int ctl_reply(Ctl *c, char *msg, int cap, int timeout_ms, volatile int *abort) {
    char line[620]; if (ctl_getline(c, line, sizeof line, timeout_ms, abort)) return -1;
    if (!isdigit((unsigned char)line[0]) || !isdigit((unsigned char)line[1]) || !isdigit((unsigned char)line[2])) return -1;
    int code = atoi(line);
    if (line[3] == '-') {
        for (;;) {
            if (ctl_getline(c, line, sizeof line, timeout_ms, abort)) return -1;
            if (atoi(line) == code && line[3] == ' ') break;
        }
    }
    if (msg && cap) snprintf(msg, cap, "%s", line[3] ? line + 4 : "");
    return code;
}
static int ctl_send(Ctl *c, const char *cmd, int timeout_ms, volatile int *abort) {
    char b[800]; int n = snprintf(b, sizeof b, "%s\r\n", cmd); if (n >= (int)sizeof b) n = sizeof b - 1;
    return nsend(c->fd, b, n, timeout_ms, abort);
}

// =====================================================================================================================
// CLIENTE
// =====================================================================================================================
static struct {
    char host[64], user[64], pass[64]; int port; struct in_addr ip;
    bool active, busy, nomlsd; Ctl c;
} C;
struct FtpFile { Ctl c; bool own, wr; int dfd; };

static void ctl_close(Ctl *c) { if (c->fd >= 0) { close(c->fd); } c->fd = -1; c->len = 0; }
static bool login(Ctl *c, char *err, int en) {
    char m[200]; c->len = 0;
    c->fd = nconnect(&C.ip, C.port, 8000);
    if (c->fd < 0) { snprintf(err, en, TR("No se pudo conectar a %s:%d"), C.host, C.port); return false; }
    int code = ctl_reply(c, m, sizeof m, 10000, NULL);
    if (code != 220) { snprintf(err, en, TR("El servidor no respondio como un servidor FTP")); ctl_close(c); return false; }
    char cmd[200]; snprintf(cmd, sizeof cmd, "USER %s", C.user);
    if (ctl_send(c, cmd, 8000, NULL) || (code = ctl_reply(c, m, sizeof m, 10000, NULL)) < 0) { snprintf(err, en, TR("Sin respuesta del servidor")); ctl_close(c); return false; }
    if (code == 331 || code == 332) {
        snprintf(cmd, sizeof cmd, "PASS %s", C.pass);
        if (ctl_send(c, cmd, 8000, NULL) || (code = ctl_reply(c, m, sizeof m, 10000, NULL)) < 0) { snprintf(err, en, TR("Sin respuesta del servidor")); ctl_close(c); return false; }
    }
    if (code != 230 && code != 202) { snprintf(err, en, TR("Usuario o contrasena incorrectos")); ctl_close(c); return false; }
    ctl_send(c, "TYPE I", 8000, NULL); ctl_reply(c, m, sizeof m, 10000, NULL);
    ctl_send(c, "OPTS UTF8 ON", 8000, NULL); ctl_reply(c, m, sizeof m, 10000, NULL);
    return true;
}
// Comando sobre una sesion; devuelve el codigo o <0 si la conexion fallo.
static int sexec(Ctl *c, const char *cmd, char *msg, int cap, int timeout_ms) {
    if (c->fd < 0) return -1;
    c->len = 0;      // se descartan restos de respuestas anteriores
    if (ctl_send(c, cmd, 8000, NULL)) return -1;
    return ctl_reply(c, msg, cap, timeout_ms, NULL);
}
// Igual en la sesion principal, reconectando una vez si se cayo (los servidores cortan las sesiones inactivas).
static int mexec(const char *cmd, char *msg, int cap) {
    char tmp[200]; if (!msg) { msg = tmp; cap = sizeof tmp; }
    int code = sexec(&C.c, cmd, msg, cap, 15000);
    if (code < 0) { ctl_close(&C.c); if (!login(&C.c, tmp, sizeof tmp)) return -1; code = sexec(&C.c, cmd, msg, cap, 15000); }
    return code;
}
bool ftpc_active(void) { return C.active; }
const char *ftpc_host(void) { return C.host; }
void ftpc_disconnect(void) {
    if (C.c.fd >= 0) { ctl_send(&C.c, "QUIT", 1000, NULL); ctl_close(&C.c); }
    C.active = false; C.busy = false;
}
bool ftpc_connect(const char *host, int port, const char *user, const char *pass, char *err, int en) {
    ftpc_disconnect();
    memset(&C, 0, sizeof C); C.c.fd = -1;
    snprintf(C.host, sizeof C.host, "%s", host); snprintf(C.user, sizeof C.user, "%s", user[0] ? user : "anonymous");
    snprintf(C.pass, sizeof C.pass, "%s", pass); C.port = port > 0 ? port : 21;
    if (nresolve(host, &C.ip)) { snprintf(err, en, TR("No se encontro el servidor \"%s\""), host); return false; }
    if (!login(&C.c, err, en)) return false;
    C.active = true; return true;
}

// abre un canal de datos pasivo en la sesion c. Devuelve el descriptor o -1.
static int data_open(Ctl *c, bool main) {
    char m[200]; int code = main ? mexec("PASV", m, sizeof m) : sexec(c, "PASV", m, sizeof m, 15000);
    int port = 0;
    if (code == 227) {
        int a, b, cc, d, e, f; const char *p = strchr(m, '(');
        if (!p || sscanf(p + 1, "%d,%d,%d,%d,%d,%d", &a, &b, &cc, &d, &e, &f) != 6) return -1;
        port = e * 256 + f;
    } else {
        code = main ? mexec("EPSV", m, sizeof m) : sexec(c, "EPSV", m, sizeof m, 15000);
        const char *p = strstr(m, "|||");
        if (code != 229 || !p) return -1;
        port = atoi(p + 3);
    }
    if (port <= 0) return -1;
    return nconnect(&C.ip, port, 8000);       // siempre a la IP del control (evita las IP internas que anuncian algunos servidores)
}

static bool parse_mlsd(char *line, VEnt *e) {
    char *sp = strchr(line, ' '); if (!sp) return false;
    *sp = 0; const char *facts = line, *name = sp + 1;
    if (!*name) return false;
    const char *t = strcasestr(facts, "type="); bool dir = false;
    if (t) {
        t += 5;
        if (!strncasecmp(t, "cdir", 4) || !strncasecmp(t, "pdir", 4)) return false;
        dir = !strncasecmp(t, "dir", 3);
    }
    const char *s = strcasestr(facts, "size="); uint64_t size = 0; if (s && !dir) size = strtoull(s + 5, NULL, 10);
    if (!strcmp(name, ".") || !strcmp(name, "..")) return false;
    snprintf(e->name, 256, "%s", name); e->dir = dir; e->size = size; return true;
}
static bool parse_list(char *line, VEnt *e) {
    if (!strncmp(line, "total", 5)) return false;
    char *p = line;
    if (strchr("d-lbcsp", line[0]) && strlen(line) > 10 && (line[1] == 'r' || line[1] == '-')) {      // estilo Unix
        char *tok[8]; int k = 0;
        for (; k < 8; k++) { while (*p == ' ') p++; if (!*p) return false; tok[k] = p; while (*p && *p != ' ') p++; }
        while (*p == ' ') p++;
        if (!*p) return false;
        char name[256]; snprintf(name, sizeof name, "%s", p);
        if (line[0] == 'l') { char *ar = strstr(name, " -> "); if (ar) *ar = 0; }
        if (!strcmp(name, ".") || !strcmp(name, "..")) return false;
        snprintf(e->name, 256, "%s", name); e->dir = line[0] == 'd' || line[0] == 'l'; e->size = e->dir ? 0 : strtoull(tok[4], NULL, 10);
        return true;
    }
    if (isdigit((unsigned char)line[0])) {                                                              // estilo DOS / IIS
        char *tok[3]; for (int k = 0; k < 3; k++) { while (*p == ' ') p++; if (!*p) return false; tok[k] = p; while (*p && *p != ' ') p++; }
        while (*p == ' ') p++;
        if (!*p || !strcmp(p, ".") || !strcmp(p, "..")) return false;
        snprintf(e->name, 256, "%s", p); e->dir = !strncasecmp(tok[2], "<DIR>", 5); e->size = e->dir ? 0 : strtoull(tok[2], NULL, 10);
        return true;
    }
    return false;
}

int ftpc_list(const char *path, VEnt *out, int max) {
    if (!C.active) return -1;
    for (int pass = 0; pass < 2; pass++) {
        bool mlsd = pass == 0 && !C.nomlsd;
        if (pass == 0 && !mlsd) continue;
        char cmd[800], m[200]; int dfd = data_open(&C.c, true);
        if (dfd < 0) return -1;
        snprintf(cmd, sizeof cmd, mlsd ? "MLSD %s" : "LIST %s", path);
        int code = mexec(cmd, m, sizeof m);
        if (code != 125 && code != 150) {
            close(dfd);
            if (mlsd && (code == 500 || code == 501 || code == 502 || code == 504)) { C.nomlsd = true; continue; }
            return -1;
        }
        size_t cap = 65536, len = 0; char *buf = (char *)malloc(cap); if (!buf) { close(dfd); return -1; }
        for (;;) {
            if (cap - len < 4096) { if (cap >= (4u << 20)) break; cap *= 2; char *nb = (char *)realloc(buf, cap); if (!nb) { free(buf); close(dfd); return -1; } buf = nb; }
            int r = nrecv(dfd, buf + len, (int)(cap - len - 1), 15000, NULL);
            if (r <= 0) break;
            len += (size_t)r;
        }
        buf[len] = 0; close(dfd);
        ctl_reply(&C.c, m, sizeof m, 15000, NULL);                                                      // 226
        int n = 0; char *save = NULL;
        for (char *ln = strtok_r(buf, "\n", &save); ln && n < max; ln = strtok_r(NULL, "\n", &save)) {
            size_t l = strlen(ln); while (l && (ln[l - 1] == '\r' || ln[l - 1] == ' ')) ln[--l] = 0;
            if (!l) continue;
            if (mlsd ? parse_mlsd(ln, &out[n]) : parse_list(ln, &out[n])) n++;
        }
        free(buf); return n;
    }
    return -1;
}
int ftpc_type(const char *path) {
    if (!C.active) return -1;
    if (!strcmp(path, "/") || !path[0]) return 1;
    char cmd[800]; snprintf(cmd, sizeof cmd, "CWD %s", path);
    int code = mexec(cmd, NULL, 0); if (code >= 200 && code < 300) return 1;
    snprintf(cmd, sizeof cmd, "SIZE %s", path);
    code = mexec(cmd, NULL, 0); if (code >= 200 && code < 300) return 0;
    // algunos servidores no tienen SIZE: se mira el listado de la carpeta
    char dir[800]; snprintf(dir, sizeof dir, "%s", path); char *s = strrchr(dir, '/');
    if (!s) return -1;
    const char *nm = s + 1; if (s == dir) s[1] = 0; else *s = 0;
    if (code != 500 && code != 502 && code != 504) return -1;
    VEnt *l = (VEnt *)malloc(1000 * sizeof *l); if (!l) return -1;
    int n = ftpc_list(dir, l, 1000), r = -1;
    for (int i = 0; i < n; i++) if (!strcmp(l[i].name, nm)) { r = l[i].dir ? 1 : 0; break; }
    free(l); return r;
}
static bool simple(const char *fmt, const char *a, const char *b, int lo, int hi) {
    if (!C.active) return false;
    char cmd[1700]; snprintf(cmd, sizeof cmd, fmt, a, b ? b : ""); int code = mexec(cmd, NULL, 0);
    return code >= lo && code < hi;
}
bool ftpc_mkdir(const char *p) { return simple("MKD %s%s", p, NULL, 200, 300); }
bool ftpc_remove(const char *p) { return simple("DELE %s%s", p, NULL, 200, 300) || simple("RMD %s%s", p, NULL, 200, 300); }
bool ftpc_rename(const char *a, const char *b) { return simple("RNFR %s%s", a, NULL, 300, 400) && simple("RNTO %s%s", b, NULL, 200, 300); }

FtpFile *ftpc_open(const char *path, bool wr) {
    if (!C.active) return NULL;
    FtpFile *f = (FtpFile *)calloc(1, sizeof *f); if (!f) return NULL;
    f->wr = wr; f->dfd = -1; f->c.fd = -1;
    bool main = !C.busy; char m[200], cmd[800];
    if (main) { f->own = false; C.busy = true; }
    else { f->own = true; if (!login(&f->c, m, sizeof m)) { free(f); return NULL; } }
    Ctl *c = main ? &C.c : &f->c;
    f->dfd = data_open(c, main);
    if (f->dfd >= 0) {
        snprintf(cmd, sizeof cmd, "%s %s", wr ? "STOR" : "RETR", path);
        int code = main ? mexec(cmd, m, sizeof m) : sexec(c, cmd, m, sizeof m, 15000);
        if (code == 125 || code == 150) return f;
        close(f->dfd);
    }
    if (f->own) { ctl_close(&f->c); } else C.busy = false;
    free(f); return NULL;
}
int ftpc_read(FtpFile *f, void *b, int n) { int r = nrecv(f->dfd, b, n, 20000, NULL); return r < 0 ? -1 : r; }
bool ftpc_write(FtpFile *f, const void *b, int n) { return nsend(f->dfd, (const char *)b, n, 20000, NULL) == 0; }
bool ftpc_close(FtpFile *f) {
    Ctl *c = f->own ? &f->c : &C.c; char m[200];
    close(f->dfd); f->dfd = -1;
    int code = ctl_reply(c, m, sizeof m, f->wr ? 60000 : 4000, NULL);
    bool ok = code >= 200 && code < 300;
    if (code < 0 && !f->wr) ok = true;                                    // lectura cortada: el servidor no contesto, se descarta la sesion
    if (code < 0) ctl_close(c);
    if (f->own) { if (c->fd >= 0) { ctl_send(c, "QUIT", 1000, NULL); ctl_close(c); } } else C.busy = false;
    if (!f->wr && code >= 400) ok = true;                                 // 426 al cortar una descarga a proposito
    free(f); return ok;
}

// =====================================================================================================================
// SERVIDOR
// =====================================================================================================================
FtpSrv FS;
static volatile int g_stop;
static SDL_atomic_t g_sessa;
#define SESS() SDL_AtomicGet(&g_sessa)
static SDL_mutex *g_vm;
static SDL_Thread *g_th;
static int g_lfd = -1, g_usb;
static bool g_readonly;
static SDL_atomic_t g_a_in, g_a_out;
#define LK() SDL_LockMutex(g_vm)
#define UK() SDL_UnlockMutex(g_vm)
#define MAXSESS 4

typedef struct {
    Ctl c; int pasv, haveport; struct sockaddr_in port; struct in_addr local, peer;
    char cwd[720], rnfr[800]; int authed, user_ok, tries;
    uint32_t rem_in, rem_out;
} Sess;

static void srv_say(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vsnprintf(FS.last, sizeof FS.last, fmt, ap); va_end(ap);
}
static void sreply(Sess *s, const char *fmt, ...) {
    char b[900]; va_list ap; va_start(ap, fmt); int n = vsnprintf(b, sizeof b - 2, fmt, ap); va_end(ap);
    if (n >= (int)sizeof b - 2) n = sizeof b - 3;
    b[n++] = '\r'; b[n++] = '\n'; nsend(s->c.fd, b, n, 10000, &g_stop);
}
static void stat_add(SDL_atomic_t *a, uint32_t *rem, int n) { *rem += (uint32_t)n; if (*rem >= 1024) { SDL_AtomicAdd(a, (int)(*rem >> 10)); *rem &= 1023; } }

// Normaliza arg respecto a cwd. Devuelve 0 = raiz virtual, 1 = ruta real (real), -1 = no valida. vp = ruta virtual normalizada.
static int spath(Sess *s, const char *arg, char *vp, int vcap, char *real, int rcap) {
    char tmp[1100]; if (arg[0] == '/') snprintf(tmp, sizeof tmp, "%s", arg); else snprintf(tmp, sizeof tmp, "%s/%s", s->cwd, arg);
    char *seg[64]; int ns = 0; char *sv = NULL;
    for (char *t = strtok_r(tmp, "/", &sv); t; t = strtok_r(NULL, "/", &sv)) {
        if (!strcmp(t, ".")) continue;
        if (!strcmp(t, "..")) { if (ns) ns--; continue; }
        if (ns >= 64) return -1;
        seg[ns++] = t;
    }
    vp[0] = 0; int o = 0;
    for (int i = 0; i < ns; i++) o += snprintf(vp + o, vcap - o, "/%s", seg[i]);
    if (!ns) { snprintf(vp, vcap, "/"); return 0; }
    const char *root; if (!strcmp(seg[0], "sd")) root = "sd:/"; else if (!strcmp(seg[0], "usb") && g_usb) root = "0:/"; else return -1;
    int r = snprintf(real, rcap, "%s", root);
    for (int i = 1; i < ns; i++) r += snprintf(real + r, rcap - r, "%s%s", i > 1 ? "/" : "", seg[i]);
    return 1;
}
static int sdata_open(Sess *s) {
    int fd = -1;
    if (s->pasv >= 0) {
        for (int w = 0; w < 100 && fd < 0 && !g_stop; w++) {
            if (nwait(s->pasv, 0, 100) > 0) { fd = accept(s->pasv, NULL, NULL); break; }
        }
        close(s->pasv); s->pasv = -1;
        if (fd >= 0) { nonblock(fd); ntune(fd); }
    } else if (s->haveport) {
        fd = nconnect(&s->port.sin_addr, ntohs(s->port.sin_port), 8000); s->haveport = 0;
    }
    return fd;
}
static void sdata_cancel(Sess *s) { if (s->pasv >= 0) { close(s->pasv); s->pasv = -1; } s->haveport = 0; }

static const char *MON[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
// Lista una carpeta en formato Unix (LIST), solo nombres (NLST) o MLSD.
static void s_list(Sess *s, const char *arg, int mode) {          // mode 0 LIST, 1 NLST, 2 MLSD
    char vp[700], real[760], a[300] = "";
    if (arg && arg[0] == '-') { const char *sp = strchr(arg, ' '); arg = sp ? sp + 1 : ""; }        // ignora opciones tipo -a / -la
    if (arg && *arg) snprintf(a, sizeof a, "%s", arg); else snprintf(a, sizeof a, ".");
    int k = spath(s, a, vp, sizeof vp, real, sizeof real);
    VEnt *l = NULL; int n = 0;
    if (k < 0) { sreply(s, TR("550 Carpeta no valida.")); sdata_cancel(s); return; }
    if (k == 0) {
        l = (VEnt *)calloc(2, sizeof *l);
        if (l) { snprintf(l[0].name, 256, "sd"); l[0].dir = true; n = 1; if (g_usb) { snprintf(l[1].name, 256, "usb"); l[1].dir = true; n = 2; } }
    } else {
        l = (VEnt *)malloc(1500 * sizeof *l); if (!l) { sreply(s, TR("451 Sin memoria.")); sdata_cancel(s); return; }
        LK(); n = vf_list(real, l, 1500);
        if (n >= 0 && n <= 400) for (int i = 0; i < n; i++) if (!l[i].dir && l[i].size == 0) {      // la SD por stdio no da el tamano al listar
            char fp[800]; snprintf(fp, sizeof fp, "%s%s%s", real, real[strlen(real) - 1] == '/' ? "" : "/", l[i].name);
            int64_t sz = vf_size(fp); if (sz > 0) l[i].size = (uint64_t)sz;
        }
        UK();
        if (n < 0) { free(l); sreply(s, TR("550 No se pudo leer la carpeta.")); sdata_cancel(s); return; }
    }
    sreply(s, TR("150 Enviando la lista."));
    int fd = sdata_open(s);
    if (fd < 0) { free(l); sreply(s, TR("425 No se pudo abrir la conexion de datos.")); return; }
    char *o = (char *)malloc(8192); int ol = 0, bad = 0;
    for (int i = 0; o && i < n && !bad; i++) {
        char ln[420]; int m;
        if (mode == 1) m = snprintf(ln, sizeof ln, "%s\r\n", l[i].name);
        else if (mode == 2) m = snprintf(ln, sizeof ln, "type=%s;size=%llu; %s\r\n", l[i].dir ? "dir" : "file", (unsigned long long)l[i].size, l[i].name);
        else m = snprintf(ln, sizeof ln, "%s 1 wiiu wiiu %llu %s  1 2000 %s\r\n", l[i].dir ? "drwxr-xr-x" : "-rw-r--r--", (unsigned long long)l[i].size, MON[0], l[i].name);
        if (m >= (int)sizeof ln) m = sizeof ln - 1;
        if (ol + m > 8192) { bad = nsend(fd, o, ol, 10000, &g_stop); ol = 0; }
        memcpy(o + ol, ln, m); ol += m;
    }
    if (o && ol && !bad) bad = nsend(fd, o, ol, 10000, &g_stop);
    free(o); free(l); close(fd);
    sreply(s, bad ? TR("426 Transferencia interrumpida.") : TR("226 Lista enviada."));
}
static void s_retr(Sess *s, const char *arg) {
    char vp[700], real[760];
    if (spath(s, arg, vp, sizeof vp, real, sizeof real) != 1) { sreply(s, TR("550 Archivo no valido.")); sdata_cancel(s); return; }
    LK(); int t = vf_type(real); VFile *f = t == 0 ? vf_open(real, false) : NULL; UK();
    if (!f) { sreply(s, TR("550 No se puede leer el archivo.")); sdata_cancel(s); return; }
    sreply(s, TR("150 Enviando el archivo."));
    int fd = sdata_open(s);
    char *buf = (char *)malloc(IOBUF); int bad = fd < 0 || !buf;
    while (!bad && !g_stop) {
        LK(); int r = vf_read(f, buf, IOBUF); UK();
        if (r < 0) { bad = 1; break; }
        if (r == 0) break;
        if (nsend(fd, buf, r, 15000, &g_stop)) { bad = 1; break; }
        stat_add(&g_a_out, &s->rem_out, r);
    }
    free(buf); LK(); vf_close(f); UK(); if (fd >= 0) close(fd);
    if (!bad) srv_say(TR("Enviado: %s"), vp);
    sreply(s, fd < 0 ? TR("425 No se pudo abrir la conexion de datos.") : bad ? TR("426 Transferencia interrumpida.") : TR("226 Archivo enviado."));
}
static void s_stor(Sess *s, const char *arg) {
    char vp[700], real[760];
    if (g_readonly) { sreply(s, TR("550 El servidor esta en modo solo lectura.")); sdata_cancel(s); return; }
    if (spath(s, arg, vp, sizeof vp, real, sizeof real) != 1 || !strcmp(real, "sd:/") || !strcmp(real, "0:/")) { sreply(s, TR("553 Nombre no valido.")); sdata_cancel(s); return; }
    LK(); if (real[0] == '0' && vf_type(real) == 0) vf_remove(real);      // el USB (exFAT) no sobrescribe: se borra antes
    VFile *f = vf_open(real, true); UK();
    if (!f) { sreply(s, TR("550 No se puede crear el archivo.")); sdata_cancel(s); return; }
    sreply(s, TR("150 Listo para recibir."));
    int fd = sdata_open(s);
    char *buf = (char *)malloc(IOBUF); int bad = fd < 0 || !buf;
    while (!bad && !g_stop) {
        int r = nrecv(fd, buf, IOBUF, 20000, &g_stop);
        if (r == 0) break;
        if (r < 0) { bad = 1; break; }
        LK(); int ok = vf_write(f, buf, r); UK();
        if (!ok) { bad = 2; break; }
        stat_add(&g_a_in, &s->rem_in, r);
    }
    free(buf); LK(); int cok = vf_close(f); UK(); if (fd >= 0) close(fd);
    if (bad || !cok) { LK(); vf_remove(real); UK(); }
    else srv_say(TR("Recibido: %s"), vp);
    sreply(s, fd < 0 ? TR("425 No se pudo abrir la conexion de datos.") : bad == 2 || !cok ? TR("452 No se pudo escribir (sin espacio o error).") : bad ? TR("426 Transferencia interrumpida.") : TR("226 Archivo recibido."));
}

static int sess_cmd(Sess *s, char *line) {              // devuelve 1 para cerrar
    char *arg = strchr(line, ' '); if (arg) { *arg++ = 0; while (*arg == ' ') arg++; } else arg = line + strlen(line);
    for (char *c = line; *c; c++) *c = (char)toupper((unsigned char)*c);
    char vp[700], real[760];
    if (!strcmp(line, "USER")) {
        s->authed = 0;
        if (!FS.pass[0]) { s->authed = 1; sreply(s, TR("230 Bienvenido a UTools.")); }
        else if (!strcmp(arg, FS.user)) { s->user_ok = 1; sreply(s, TR("331 Se necesita la contrasena.")); }
        else { s->user_ok = 0; sreply(s, TR("331 Se necesita la contrasena.")); }
        return 0;
    }
    if (!strcmp(line, "PASS")) {
        if (s->authed) { sreply(s, TR("230 Ya has iniciado sesion.")); return 0; }
        if (s->user_ok && !strcmp(arg, FS.pass)) { s->authed = 1; sreply(s, TR("230 Sesion iniciada.")); srv_say(TR("Cliente %s: sesion iniciada"), inet_ntoa(s->peer)); }
        else { SDL_Delay(800); sreply(s, TR("530 Usuario o contrasena incorrectos.")); srv_say(TR("Cliente %s: contrasena incorrecta"), inet_ntoa(s->peer)); if (++s->tries >= 3) return 1; }
        return 0;
    }
    if (!strcmp(line, "QUIT")) { sreply(s, TR("221 Hasta pronto.")); return 1; }
    if (!strcmp(line, "NOOP")) { sreply(s, "200 Ok."); return 0; }
    if (!strcmp(line, "SYST")) { sreply(s, "215 UNIX Type: L8"); return 0; }
    if (!strcmp(line, "OPTS")) { sreply(s, "200 Ok."); return 0; }
    if (!strcmp(line, "FEAT")) { const char *F = TR("211-Funciones:\r\n UTF8\r\n MLSD\r\n SIZE\r\n EPSV\r\n211 Fin\r\n"); nsend(s->c.fd, F, (int)strlen(F), 5000, &g_stop); return 0; }
    if (!s->authed) { sreply(s, TR("530 Inicia sesion primero.")); return 0; }
    if (!strcmp(line, "PWD") || !strcmp(line, "XPWD")) { sreply(s, TR("257 \"%s\" es la carpeta actual."), s->cwd); return 0; }
    if (!strcmp(line, "TYPE") || !strcmp(line, "MODE") || !strcmp(line, "STRU")) { sreply(s, "200 Ok."); return 0; }
    if (!strcmp(line, "CWD") || !strcmp(line, "XCWD") || !strcmp(line, "CDUP")) {
        int k = spath(s, !strcmp(line, "CDUP") ? ".." : arg, vp, sizeof vp, real, sizeof real);
        int ok = k == 0; if (k == 1) { LK(); ok = vf_type(real) == 1; UK(); }
        if (ok) { snprintf(s->cwd, sizeof s->cwd, "%s", vp); sreply(s, TR("250 Carpeta cambiada.")); } else sreply(s, TR("550 La carpeta no existe."));
        return 0;
    }
    if (!strcmp(line, "PASV") || !strcmp(line, "EPSV")) {
        sdata_cancel(s);
        // Se pide un puerto libre al sistema (0); si la consola no lo permite se prueba el rango 50000-50099.
        int fd = -1; struct sockaddr_in a;
        for (int t = 0; t < 101 && fd < 0; t++) {
            int f = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (f < 0) break;
            nonblock(f); ntune(f);
            memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons((uint16_t)(t ? 49999 + t : 0));
            socklen_t al = sizeof a;
            if (bind(f, (struct sockaddr *)&a, sizeof a) == 0 && listen(f, 1) == 0 && getsockname(f, (struct sockaddr *)&a, &al) == 0 && a.sin_port) fd = f; else close(f);
        }
        if (fd < 0) { sreply(s, TR("425 No se pudo abrir el puerto.")); return 0; }
        s->pasv = fd; int p = ntohs(a.sin_port); unsigned ip = ntohl(s->local.s_addr);
        if (line[0] == 'E') sreply(s, TR("229 Modo pasivo extendido (|||%d|)"), p);
        else sreply(s, TR("227 Modo pasivo (%u,%u,%u,%u,%d,%d)"), ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, p >> 8, p & 255);
        return 0;
    }
    if (!strcmp(line, "PORT")) {
        int a, b, c, d, e, f; sdata_cancel(s);
        if (sscanf(arg, "%d,%d,%d,%d,%d,%d", &a, &b, &c, &d, &e, &f) != 6) { sreply(s, TR("501 Parametros no validos.")); return 0; }
        char ipb[32]; snprintf(ipb, sizeof ipb, "%d.%d.%d.%d", a, b, c, d);
        memset(&s->port, 0, sizeof s->port); s->port.sin_family = AF_INET; s->port.sin_addr.s_addr = inet_addr(ipb); s->port.sin_port = htons((uint16_t)(e * 256 + f));
        if (s->port.sin_addr.s_addr != s->peer.s_addr) { sreply(s, TR("501 Solo se admite el equipo que esta conectado.")); return 0; }   // evita el "bounce attack"
        s->haveport = 1; sreply(s, "200 Ok."); return 0;
    }
    if (!strcmp(line, "LIST")) { s_list(s, arg, 0); return 0; }
    if (!strcmp(line, "NLST")) { s_list(s, arg, 1); return 0; }
    if (!strcmp(line, "MLSD")) { s_list(s, arg, 2); return 0; }
    if (!strcmp(line, "RETR")) { s_retr(s, arg); return 0; }
    if (!strcmp(line, "STOR")) { s_stor(s, arg); return 0; }
    if (!strcmp(line, "SIZE")) {
        int64_t sz = -1; if (spath(s, arg, vp, sizeof vp, real, sizeof real) == 1) { LK(); if (vf_type(real) == 0) sz = vf_size(real); UK(); }
        if (sz >= 0) sreply(s, "213 %lld", (long long)sz); else sreply(s, TR("550 No es un archivo."));
        return 0;
    }
    if (!strcmp(line, "DELE") || !strcmp(line, "RMD") || !strcmp(line, "XRMD") || !strcmp(line, "MKD") || !strcmp(line, "XMKD") || !strcmp(line, "RNFR") || !strcmp(line, "RNTO")) {
        if (g_readonly) { sreply(s, TR("550 El servidor esta en modo solo lectura.")); return 0; }
        if (spath(s, arg, vp, sizeof vp, real, sizeof real) != 1 || !strcmp(real, "sd:/") || !strcmp(real, "0:/")) { sreply(s, TR("550 Ruta no valida.")); return 0; }
        if (!strcmp(line, "MKD") || !strcmp(line, "XMKD")) { LK(); int ok = vf_mkdir(real); UK(); if (ok) sreply(s, TR("257 \"%s\" creada."), vp); else sreply(s, TR("550 No se pudo crear la carpeta.")); }
        else if (!strcmp(line, "RNFR")) { LK(); int t = vf_type(real); UK(); if (t < 0) sreply(s, TR("550 No existe.")); else { snprintf(s->rnfr, sizeof s->rnfr, "%s", real); sreply(s, TR("350 Indica el nuevo nombre.")); } }
        else if (!strcmp(line, "RNTO")) {
            if (!s->rnfr[0]) sreply(s, TR("503 Usa RNFR antes."));
            else if (s->rnfr[0] != real[0]) sreply(s, TR("553 No se puede mover entre la SD y el USB."));
            else { LK(); int ok = vf_rename(s->rnfr, real); UK(); if (ok) { srv_say(TR("Renombrado: %s"), vp); sreply(s, TR("250 Renombrado.")); } else sreply(s, TR("550 No se pudo renombrar.")); }
            s->rnfr[0] = 0;
        } else {
            LK(); int t = vf_type(real), ok = 0;
            int isdel = line[0] == 'D';
            if (t >= 0 && (isdel ? t == 0 : t == 1)) ok = vf_remove(real);
            UK();
            if (ok) { srv_say(TR("Borrado: %s"), vp); sreply(s, TR("250 Borrado.")); } else sreply(s, TR("550 No se pudo borrar."));
        }
        return 0;
    }
    sreply(s, TR("502 Comando no admitido."));
    return 0;
}

static int sess_main(void *p) {
    Sess *s = (Sess *)p; char line[1100];
    s->pasv = -1; snprintf(s->cwd, sizeof s->cwd, "/");
    sreply(s, TR("220 UTools FTP listo."));
    for (;;) {
        int r = ctl_getline(&s->c, line, sizeof line, 300000, &g_stop);
        if (r) break;
        if (sess_cmd(s, line)) break;
    }
    sdata_cancel(s); close(s->c.fd);
    srv_say(TR("Cliente %s desconectado"), inet_ntoa(s->peer));
    free(s);
    FS.clients = SDL_AtomicAdd(&g_sessa, -1) - 1;
    return 0;
}

static int srv_main(void *arg) {
    (void)arg;
    while (!g_stop) {
        if (nwait(g_lfd, 0, 200) <= 0) { FS.kb_in = SDL_AtomicGet(&g_a_in); FS.kb_out = SDL_AtomicGet(&g_a_out); continue; }
        struct sockaddr_in pa; socklen_t pl = sizeof pa; int fd = accept(g_lfd, (struct sockaddr *)&pa, &pl);
        if (fd < 0) continue;
        nonblock(fd); ntune(fd);
        Sess *s = (Sess *)calloc(1, sizeof *s);
        if (!s || SESS() >= MAXSESS) { nsend(fd, TR("421 Demasiados clientes conectados.\r\n"), 37, 2000, NULL); close(fd); free(s); continue; }
        s->c.fd = fd; s->peer = pa.sin_addr;
        struct sockaddr_in la; socklen_t ll = sizeof la; if (getsockname(fd, (struct sockaddr *)&la, &ll) == 0) s->local = la.sin_addr;
        FS.clients = SDL_AtomicAdd(&g_sessa, 1) + 1;
        srv_say(TR("Cliente %s conectado"), inet_ntoa(pa.sin_addr));
        SDL_Thread *t = SDL_CreateThread(sess_main, "ftps", s);
        if (t) SDL_DetachThread(t); else { close(fd); free(s); FS.clients = SDL_AtomicAdd(&g_sessa, -1) - 1; }
    }
    close(g_lfd); g_lfd = -1;
    for (int w = 0; w < 100 && SESS() > 0; w++) SDL_Delay(50);          // las sesiones ven g_stop y terminan
    return 0;
}

bool ftps_start(int port, bool usepass, bool readonly, char *err, int en) {
    if (FS.run) return true;
    memset(&FS, 0, sizeof FS); g_stop = 0; SDL_AtomicSet(&g_sessa, 0); g_readonly = readonly;
    SDL_AtomicSet(&g_a_in, 0); SDL_AtomicSet(&g_a_out, 0);
    g_vm = SDL_CreateMutex(); if (!g_vm) { snprintf(err, en, TR("No se pudo crear el bloqueo interno.")); return false; }
    int fd = -1, ports[3] = {port, 2121, 0}, got = 0;
    for (int i = 0; i < 3 && !got; i++) {
        if (i && ports[i] == ports[0]) continue;
        fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (fd < 0) break;
        int one = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons((uint16_t)ports[i]);
        if (bind(fd, (struct sockaddr *)&a, sizeof a) == 0 && listen(fd, 4) == 0) { socklen_t al = sizeof a; getsockname(fd, (struct sockaddr *)&a, &al); FS.port = ntohs(a.sin_port); got = 1; }
        else { close(fd); fd = -1; }
    }
    if (!got) { snprintf(err, en, TR("No se pudo abrir el puerto del servidor. Revisa la conexion de red de la consola.")); SDL_DestroyMutex(g_vm); g_vm = NULL; return false; }
    nonblock(fd); g_lfd = fd;
    snprintf(FS.user, sizeof FS.user, "utools"); FS.readonly = readonly;
    if (usepass) { uint32_t x = SDL_GetTicks() * 2654435761u + 12345u; x ^= x >> 13; snprintf(FS.pass, sizeof FS.pass, "%04u", (unsigned)((x ^ (x >> 7)) % 10000)); }
    ftp_local_ip(FS.ip, sizeof FS.ip);
    LK(); g_usb = vf_usb_mount() ? 1 : 0; UK(); FS.usb = g_usb;
    srv_say(TR("Servidor iniciado"));
    g_th = SDL_CreateThread(srv_main, "ftpsrv", NULL);
    if (!g_th) { close(g_lfd); g_lfd = -1; if (g_usb) vf_usb_unmount(); SDL_DestroyMutex(g_vm); g_vm = NULL; snprintf(err, en, TR("No se pudo crear el hilo del servidor.")); return false; }
    FS.run = 1; return true;
}
void ftps_stop(void) {
    if (!FS.run) return;
    g_stop = 1; if (g_th) SDL_WaitThread(g_th, NULL); g_th = NULL;
    FS.run = 0; FS.clients = 0;
    if (g_usb) { vf_usb_unmount(); g_usb = 0; }
    if (g_vm) { SDL_DestroyMutex(g_vm); g_vm = NULL; }
}
