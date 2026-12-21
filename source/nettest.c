// Test de velocidad de Internet para UTools. Ver nettest.h.
//
// Como funciona (todo medido, nada simulado):
//  1) LATENCIA: tiempo del "apreton de manos" TCP (connect) contra cada servidor; se elige el mas rapido y se repite 5 veces
//     para sacar la media y la variacion (jitter).
//  2) DESCARGA: varias conexiones HTTP GET en paralelo; se cuentan los bytes que de verdad llegan con recv().
//  3) SUBIDA: varias conexiones HTTP POST en paralelo; se cuentan los bytes enviados y el reloj no se para hasta que el
//     servidor confirma haber recibido todo (asi no se infla el resultado con lo que queda en los buffers de la consola).
//  Velocidad = bytes * 8 / segundos (Mbit/s, base 10, como la contratan los operadores). El cronometro empieza cuando todas
//  las conexiones estan abiertas (no cuenta DNS ni el establecimiento TCP).
// Solo HTTP (puerto 80): la consola no tiene TLS en esta app. Si un servidor falla se prueba el siguiente.
#include "nettest.h"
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
#ifdef NT_TESTING
#include <sys/ioctl.h>
#endif
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>

NetTest NT;

typedef struct { const char *host; int port; const char *down; const char *up; } NTServer;
#ifdef NT_TESTING
#include "nt_test_servers.h"
#else
// Servidores de pruebas publicos por HTTP. Se mide la latencia a todos y se usa el mas cercano que responda.
static const NTServer SRV[] = {
    {"speedtest.tele2.net",    80, "/100MB.zip",            "/upload.php"},   // Tele2 (red anycast, descarga y subida)
    {"cachefly.cachefly.net",  80, "/100mb.test",           NULL},            // CacheFly (CDN con muchos nodos)
    {"2.testdebit.info",       80, "/fichiers/100Mo.dat",   "/"},             // testdebit.info (Francia)
    {"proof.ovh.net",          80, "/files/100Mb.dat",      NULL},            // OVH (Francia)
};
#endif
#define NSRV ((int)(sizeof SRV / sizeof SRV[0]))

#ifdef MSG_NOSIGNAL
#define NT_SENDFLAGS MSG_NOSIGNAL
#else
#define NT_SENDFLAGS 0
#endif

#define BUFSZ 65536
#define MAXW 8
#define CAP_SECS 20.0          // limite de tiempo por fase (en una conexion lenta se mide lo que de tiempo a mover)
#define IDLE_MS 10000          // sin recibir/enviar nada durante tanto tiempo = error

static volatile int g_go, g_stop;
static uint64_t t_now(void) { return SDL_GetPerformanceCounter(); }
static double t_diff(uint64_t a, uint64_t b) { return b > a ? (double)(b - a) / (double)SDL_GetPerformanceFrequency() : 0.0; }
#define ABORT() (g_stop || NT.cancel)

typedef struct { char host[64]; int port; char path[256]; struct in_addr ip; int has_ip; } Ep;
typedef struct {
    Ep ep; uint64_t share; int up;
    volatile uint32_t bytes; volatile int state; volatile uint64_t end;   // state: 0 conectando, 1 listo, 3 termino, -1 error
    char err[72];
} Wk;

// ---------- utilidades de socket ----------
static int wait_fd(int fd, int wr, int ms) {
    fd_set s; FD_ZERO(&s); FD_SET(fd, &s);
    struct timeval tv; tv.tv_sec = ms / 1000; tv.tv_usec = (ms % 1000) * 1000;
    return select(fd + 1, wr ? NULL : &s, wr ? &s : NULL, NULL, &tv);
}
static int would_block(int e) { return e == EWOULDBLOCK || e == EAGAIN || e == EINTR; }

static void tune(int fd) {
    int one = 1;
#ifdef SO_WINSCALE
    setsockopt(fd, SOL_SOCKET, SO_WINSCALE, &one, sizeof one);      // ventana TCP grande: imprescindible con servidores lejanos
#endif
#ifdef SO_TCPSACK
    setsockopt(fd, SOL_SOCKET, SO_TCPSACK, &one, sizeof one);
#endif
    (void)one;
    static const int sizes[2] = {0x20000, 0x10000};
    for (int i = 0; i < 2; i++) if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &sizes[i], sizeof(int)) == 0) break;
    for (int i = 0; i < 2; i++) if (setsockopt(fd, SOL_SOCKET, SO_SNDBUF, &sizes[i], sizeof(int)) == 0) break;
}

static volatile int g_lasterr;      // ultimo errno de un connect fallido (para el diagnostico)
static int open_conn1(const struct in_addr *ip, int port, int timeout_ms, double *ms, int dotune) {
    int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd < 0) { g_lasterr = errno; return -1; }
    int fl = fcntl(fd, F_GETFL, 0); if (fl < 0) fl = 0;
    fcntl(fd, F_SETFL, fl | O_NONBLOCK);
    if (dotune) tune(fd);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr = *ip;
    uint64_t t0 = t_now();
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) {
        if (errno != EINPROGRESS && !would_block(errno) && errno != EALREADY && errno != EISCONN) { g_lasterr = errno; close(fd); return -1; }
        if (errno != EISCONN) {
            int waited = 0;
            for (;;) {
                if (ABORT()) { close(fd); return -2; }
                int r = wait_fd(fd, 1, 100);
                if (r > 0) {
                    int err = 0; socklen_t l = sizeof err;
                    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &l) != 0 || !err) break;
                    // SO_ERROR distinto de 0: en la Wii U no siempre es fiable; se confirma llamando otra vez a connect()
                    if (connect(fd, (struct sockaddr *)&a, sizeof a) == 0 || errno == EISCONN) break;
                    if (errno == EINPROGRESS || errno == EALREADY || would_block(errno)) { SDL_Delay(20); }
                    else { g_lasterr = errno; close(fd); return -1; }
                } else if (r < 0) { g_lasterr = errno; close(fd); return -1; }
                waited += 100; if (waited >= timeout_ms) { g_lasterr = ETIMEDOUT; close(fd); return -3; }
            }
        }
    }
    if (ms) *ms = t_diff(t0, t_now()) * 1000.0;
    return fd;
}
// Abre una conexion TCP (no bloqueante, con limite de tiempo). Devuelve el descriptor o <0 (-2 cancelado, -3 tiempo agotado).
// Si falla con los ajustes de buffer/ventana, reintenta con los de fabrica de la consola.
static int open_conn(const struct in_addr *ip, int port, int timeout_ms, double *ms) {
    int fd = open_conn1(ip, port, timeout_ms, ms, 1);
    if (fd < 0 && fd != -2 && !ABORT()) fd = open_conn1(ip, port, timeout_ms, ms, 0);
    return fd;
}

static int resolve(const char *host, struct in_addr *out) {
    in_addr_t n = inet_addr(host);
    if (n != (in_addr_t)-1) { out->s_addr = n; return 0; }
    struct hostent *h = gethostbyname(host);
    if (!h || h->h_addrtype != AF_INET || !h->h_addr_list || !h->h_addr_list[0]) return -1;
    memcpy(out, h->h_addr_list[0], sizeof *out);
    return 0;
}

static int send_all(int fd, const char *p, int n) {
    int off = 0, idle = 0;
    while (off < n) {
        if (ABORT()) return -2;
        int r = (int)send(fd, p + off, n - off, NT_SENDFLAGS);
        if (r > 0) { off += r; idle = 0; continue; }
        if (r < 0 && (would_block(errno) || errno == ENOBUFS)) {
            int w = wait_fd(fd, 1, 100);
            if (w < 0) return -1;
            if (w == 0 && (idle += 100) > IDLE_MS) return -3;
            continue;
        }
        return -1;
    }
    return 0;
}

// ---------- HTTP ----------
typedef struct { int status, body_off, got; long long clen; char loc[256]; } Head;
static int read_head(int fd, char *buf, int cap, Head *h, int timeout_ms) {
    int got = 0; h->status = 0; h->clen = -1; h->loc[0] = 0; h->body_off = 0;
    uint64_t t0 = t_now(); char *e = NULL;
    while (got < cap - 1) {
        int n = (int)recv(fd, buf + got, cap - 1 - got, 0);
        if (n > 0) { got += n; buf[got] = 0; e = strstr(buf, "\r\n\r\n"); if (e) break; continue; }
        if (n == 0) return -1;
        if (!would_block(errno)) return -1;
        if (ABORT()) return -2;
        if (t_diff(t0, t_now()) * 1000.0 > timeout_ms) return -3;
        if (wait_fd(fd, 0, 100) < 0) return -1;
    }
    if (!e) return -1;
    h->body_off = (int)(e + 4 - buf); h->got = got;
    if (sscanf(buf, "HTTP/%*d.%*d %d", &h->status) != 1) return -1;
    for (char *p = strstr(buf, "\r\n"); p && p < e; ) {
        p += 2; if (p >= e) break;
        if (!strncasecmp(p, "Content-Length:", 15)) h->clen = atoll(p + 15);
        else if (!strncasecmp(p, "Location:", 9)) {
            const char *v = p + 9; while (*v == ' ') v++;
            int i = 0; while (v[i] && v[i] != '\r' && v[i] != '\n' && i < (int)sizeof h->loc - 1) { h->loc[i] = v[i]; i++; } h->loc[i] = 0;
        }
        p = strstr(p, "\r\n");
    }
    return 0;
}

// Interpreta una URL absoluta http://host[:puerto]/ruta o una ruta relativa /ruta. Devuelve 0 si no es compatible (https, etc.).
static int parse_url(const char *u, Ep *ep) {
    if (u[0] == '/') { snprintf(ep->path, sizeof ep->path, "%s", u); return 1; }
    if (strncasecmp(u, "http://", 7)) return 0;
    u += 7;
    char host[64]; int i = 0, port = 80;
    while (*u && *u != '/' && *u != ':' && i < (int)sizeof host - 1) host[i++] = *u++;
    host[i] = 0; if (!i) return 0;
    if (*u == ':') { port = atoi(u + 1); while (*u && *u != '/') u++; if (port <= 0 || port > 65535) return 0; }
    if (strcmp(host, ep->host) || port != ep->port) { snprintf(ep->host, sizeof ep->host, "%s", host); ep->port = port; ep->has_ip = 0; }
    snprintf(ep->path, sizeof ep->path, "%s", *u ? u : "/");
    return 1;
}

static int build_req(char *out, int cap, const Ep *ep, int up, uint64_t clen) {
    if (!up) return snprintf(out, cap, "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: UTools-WiiU\r\nAccept: */*\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n", ep->path, ep->host);
    return snprintf(out, cap, "POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: UTools-WiiU\r\nAccept: */*\r\nContent-Type: application/octet-stream\r\nContent-Length: %llu\r\nConnection: close\r\n\r\n", ep->path, ep->host, (unsigned long long)clen);
}

// Comprueba que la URL de descarga responde 200 (siguiendo hasta 3 redirecciones http). Devuelve 0 si va bien y el tamano del archivo en *clen.
static int probe_down(Ep *ep, long long *clen, char *err, int en) {
    char buf[4096], req[600];
    for (int hop = 0; hop < 4; hop++) {
        if (!ep->has_ip) { if (resolve(ep->host, &ep->ip)) { snprintf(err, en, TR("No se pudo resolver %s"), ep->host); return -1; } ep->has_ip = 1; }
        int fd = open_conn(&ep->ip, ep->port, 5000, NULL);
        if (fd < 0) { snprintf(err, en, TR("No se pudo conectar a %s"), ep->host); return -1; }
        Head h; int n = build_req(req, sizeof req, ep, 0, 0);
        int rc = send_all(fd, req, n); if (!rc) rc = read_head(fd, buf, sizeof buf, &h, 8000);
        close(fd);
        if (rc) { snprintf(err, en, TR("%s no respondio"), ep->host); return -1; }
        if (h.status == 200) { *clen = h.clen; return 0; }
        if ((h.status == 301 || h.status == 302 || h.status == 303 || h.status == 307 || h.status == 308) && h.loc[0]) {
            if (!parse_url(h.loc, ep)) { snprintf(err, en, TR("%s redirige a HTTPS (no compatible)"), ep->host); return -1; }
            continue;
        }
        snprintf(err, en, TR("%s respondio HTTP %d"), ep->host, h.status); return -1;
    }
    snprintf(err, en, TR("Demasiadas redirecciones en %s"), ep->host); return -1;
}

// ---------- hilos de transferencia ----------
static void wk_fail(Wk *w, const char *m) { snprintf(w->err, sizeof w->err, "%s", m); w->end = t_now(); w->state = -1; }

static uint32_t tx_pending(int fd) {        // bytes que siguen en el buffer de envio de la consola (aun no salidos / confirmados)
#ifdef SO_TXDATA
    int v = 0; socklen_t l = sizeof v;
    if (getsockopt(fd, SOL_SOCKET, SO_TXDATA, &v, &l) == 0 && v > 0 && v <= 0x100000) return (uint32_t)v;
#elif defined(NT_TESTING)
    int v = 0; if (ioctl(fd, TIOCOUTQ, &v) == 0 && v > 0) return (uint32_t)v;      // equivalente en el PC, solo para las pruebas
#else
    (void)fd;
#endif
    return 0;
}

static int wk_main(void *p) {
    Wk *w = (Wk *)p; char *buf = (char *)malloc(BUFSZ); int fd = -1;
    if (!buf) { wk_fail(w, TR("Sin memoria")); return 0; }
    fd = open_conn(&w->ep.ip, w->ep.port, 8000, NULL);
    if (fd < 0) { wk_fail(w, fd == -2 ? TR("Cancelado") : TR("No se pudo conectar")); goto out; }
    w->state = 1;
    while (!g_go && !ABORT()) SDL_Delay(2);                      // todas las conexiones arrancan a la vez
    if (ABORT()) { w->end = t_now(); w->state = 3; goto out; }
    {
        char req[640]; int n = build_req(req, sizeof req, &w->ep, w->up, w->share);
        if (send_all(fd, req, n)) { wk_fail(w, TR("No se pudo enviar la peticion")); goto out; }
    }
    if (!w->up) {                                                 // ---- descarga ----
        Head h; int rc = read_head(fd, buf, 8192, &h, 10000);
        if (rc) { if (!ABORT()) wk_fail(w, TR("El servidor no respondio")); else { w->end = t_now(); w->state = 3; } goto out; }
        if (h.status != 200 && h.status != 206) { char m[48]; snprintf(m, sizeof m, TR("El servidor respondio HTTP %d"), h.status); wk_fail(w, m); goto out; }
        uint64_t first = (uint64_t)(h.got - h.body_off); if (first > w->share) first = w->share;
        w->bytes += (uint32_t)first;
        int idle = 0;
        while (w->bytes < w->share && !ABORT()) {
            uint64_t want = w->share - w->bytes; if (want > BUFSZ) want = BUFSZ;
            int n = (int)recv(fd, buf, (size_t)want, 0);
            if (n > 0) { w->bytes += (uint32_t)n; idle = 0; continue; }
            if (n == 0) break;                                    // el servidor cerro: archivo mas corto de lo previsto
            if (!would_block(errno)) { wk_fail(w, TR("Error de lectura")); goto out; }
            int r = wait_fd(fd, 0, 100);
            if (r < 0) { wk_fail(w, TR("Error de lectura")); goto out; }
            if (r == 0 && (idle += 100) > IDLE_MS) { wk_fail(w, TR("Sin datos (tiempo agotado)")); goto out; }
        }
        w->end = t_now(); w->state = 3;
    } else {                                                      // ---- subida ----
        uint32_t x = 0x9E3779B9u ^ (uint32_t)(uintptr_t)w; for (int i = 0; i < BUFSZ / 4; i++) { x = x * 1664525u + 1013904223u; ((uint32_t *)buf)[i] = x; }
        uint64_t sent = 0; int idle = 0;
        while (sent < w->share && !ABORT()) {
            uint64_t want = w->share - sent; if (want > 32768) want = 32768;
            int n = (int)send(fd, buf, (size_t)want, NT_SENDFLAGS);
            if (n > 0) { sent += (uint64_t)n; w->bytes += (uint32_t)n; idle = 0; continue; }
            if (n < 0 && (would_block(errno) || errno == ENOBUFS)) {
                int r = wait_fd(fd, 1, 100);
                if (r < 0) { wk_fail(w, TR("Error de envio")); goto out; }
                if (r == 0 && (idle += 100) > IDLE_MS) { wk_fail(w, TR("Envio detenido (tiempo agotado)")); goto out; }
                continue;
            }
            wk_fail(w, TR("Error de envio")); goto out;
        }
        if (ABORT()) {                                            // parado a medias: lo que aun esta en el buffer de envio no cuenta
            uint32_t pend = tx_pending(fd); w->bytes = w->bytes > pend ? w->bytes - pend : 0;
            w->end = t_now(); w->state = 3; goto out;
        }
        Head h; int rc = read_head(fd, buf, 4096, &h, 12000);     // el reloj sigue hasta que el servidor confirma que lo recibio todo
        w->end = t_now();
        if (rc == -2) { w->state = 3; goto out; }
        if (rc == 0 && (h.status < 200 || h.status >= 300)) { char m[48]; snprintf(m, sizeof m, TR("El servidor respondio HTTP %d"), h.status); wk_fail(w, m); goto out; }
        if (rc) { wk_fail(w, TR("El servidor no confirmo la recepcion")); goto out; }
        w->state = 3;
    }
out:
    if (fd >= 0) close(fd);
    free(buf);
    return 0;
}

// Ejecuta una fase (descarga o subida) contra un servidor con nconn conexiones. Rellena NT.d[d].
static void run_dir(int d, const Ep *ep, uint64_t target, int nconn, uint64_t share_cap) {
    NTDir *D = &NT.d[d]; Wk wk[MAXW]; SDL_Thread *th[MAXW]; int started = 0;
    if (nconn > MAXW) nconn = MAXW;
    uint64_t share = target / (uint64_t)nconn; if (share_cap && share > share_cap) share = share_cap;
    if (share < 65536) { share = 65536; }
    target = share * (uint64_t)nconn;
    D->bytes = 0; D->target = target; D->secs = D->live = D->mbps = 0; D->conns = nconn; D->note[0] = 0; D->state = NTS_RUN;
    snprintf(D->server, sizeof D->server, "%s", ep->host);
    g_go = g_stop = 0;
    memset(wk, 0, sizeof wk);
    for (int i = 0; i < nconn; i++) {
        wk[i].ep = *ep; wk[i].share = share; wk[i].up = d;
        th[i] = SDL_CreateThread(wk_main, "ntw", &wk[i]);
        if (th[i]) started++; else { snprintf(wk[i].err, sizeof wk[i].err, TR("No se pudo crear el hilo")); wk[i].state = -1; }
    }
    // esperar a que las conexiones esten abiertas (o hayan fallado)
    uint64_t tw = t_now(); int ready = 0;
    for (;;) {
        ready = 0; int pending = 0;
        for (int i = 0; i < nconn; i++) { if (wk[i].state == 1) ready++; else if (wk[i].state == 0 && th[i]) pending++; }
        if (!pending || NT.cancel || t_diff(tw, t_now()) > 12.0) break;
        SDL_Delay(10);
    }
    uint64_t t0 = t_now(), tstop = 0; int capped = 0;
    if (ready > 0 && !NT.cancel) {
        t0 = t_now(); g_go = 1;
        struct { uint64_t t, b; } smp[64]; int ns = 0;
        for (;;) {
            SDL_Delay(50);
            uint64_t sum = 0; int alive = 0;
            for (int i = 0; i < nconn; i++) { sum += wk[i].bytes; if (th[i] && wk[i].state != 3 && wk[i].state != -1) alive++; }
            uint64_t tn = t_now(); double el = t_diff(t0, tn);
            D->bytes = sum > target ? target : sum; D->secs = el;
            if (ns == 64) { memmove(smp, smp + 1, 63 * sizeof smp[0]); ns--; }
            smp[ns].t = tn; smp[ns].b = sum; ns++;
            int j = 0; while (j < ns - 1 && t_diff(smp[j].t, tn) > 1.5) j++;
            double dt = t_diff(smp[j].t, tn); if (dt > 0.2) D->live = (double)(sum - smp[j].b) * 8.0 / 1e6 / dt; else if (el > 0.1) D->live = (double)sum * 8.0 / 1e6 / el;
            if (!alive) break;
            if (NT.cancel) { tstop = tn; g_stop = 1; break; }
            if (el >= CAP_SECS) { tstop = tn; capped = 1; g_stop = 1; break; }
        }
    } else g_stop = 1;
    for (int i = 0; i < nconn; i++) if (th[i]) SDL_WaitThread(th[i], NULL);
    // resultado
    uint64_t sum = 0, endt = 0; int errs = 0; const char *e1 = NULL;
    for (int i = 0; i < nconn; i++) {
        sum += wk[i].bytes; if (wk[i].end > endt) endt = wk[i].end;
        if (wk[i].state == -1) { errs++; if (!e1) e1 = wk[i].err; }
    }
    if (tstop) endt = tstop; else if (!endt) endt = t_now();
    double secs = t_diff(t0, endt);
    D->bytes = sum > target ? target : sum; D->secs = secs;
    if (NT.cancel) { D->state = NTS_PEND; snprintf(D->note, sizeof D->note, TR("Cancelado")); return; }
    if (sum >= 32768 && secs > 0.05 && ready > 0) {
        D->mbps = (double)sum * 8.0 / 1e6 / secs; D->live = D->mbps; D->state = NTS_OK;
        if (capped) snprintf(D->note, sizeof D->note, TR("Medido durante %.0f s (limite de tiempo); se movio el %d %% de los datos previstos."), CAP_SECS, (int)(100.0 * (double)D->bytes / (double)target));
        else if (sum < target) snprintf(D->note, sizeof D->note, TR("El servidor envio menos datos de los previstos (%d %%)."), (int)(100.0 * (double)sum / (double)target));
        if (errs && !capped) snprintf(D->note, sizeof D->note, TR("%d de %d conexiones fallaron: %s"), errs, nconn, e1 ? e1 : "error");
    } else {
        D->state = NTS_ERR; D->mbps = 0;
        snprintf(D->note, sizeof D->note, "%s", e1 ? e1 : (ready == 0 ? TR("No se pudo abrir ninguna conexion") : TR("No se transfirieron datos")));
    }
}

// ---------- hilo principal del test ----------
static void sort_by_ms(int *ord, const double *ms, int n) {
    for (int i = 1; i < n; i++) { int v = ord[i], j = i - 1; while (j >= 0 && ms[ord[j]] > ms[v]) { ord[j + 1] = ord[j]; j--; } ord[j + 1] = v; }
}

static int nt_thread(void *arg) {
    int mb = (int)(intptr_t)arg; if (mb < 1) mb = 25; if (mb > 400) mb = 400;
    uint64_t target = (uint64_t)mb << 20;
    struct in_addr ip[NSRV]; double ms[NSRV]; int ord[NSRV], nok = 0;
    NT.phase = NT_PING; NT.ping_state = NTS_RUN;
    int dns_fail = 0, con_fail = 0, lasterr = 0;
    for (int pass = 0; pass < 2 && !nok && !NT.cancel; pass++) {      // 2 pasadas: la red de la consola puede tardar en estar lista
        dns_fail = con_fail = 0;
        for (int i = 0; i < NSRV && !NT.cancel; i++) {
            ms[i] = 1e9;
            if (resolve(SRV[i].host, &ip[i])) { dns_fail++; continue; }
            double t; int fd = open_conn(&ip[i], SRV[i].port, 6000, &t);
            if (fd >= 0) { close(fd); ms[i] = t; ord[nok++] = i; } else { con_fail++; lasterr = g_lasterr; }
        }
        if (!nok && pass == 0) SDL_Delay(1500);
    }
    if (NT.cancel) { NT.ping_state = NTS_PEND; goto fin; }
    if (!nok) {
        NT.ping_state = NTS_ERR;
        snprintf(NT.ping_note, sizeof NT.ping_note, TR("No se pudo contactar con ningun servidor (DNS fallido: %d de %d, conexion fallida: %d, error %d)."), dns_fail, NSRV, con_fail, lasterr);
        for (int k = 0; k < 2; k++) { NT.d[k].state = NTS_ERR; snprintf(NT.d[k].note, sizeof NT.d[k].note, TR("Omitido: sin conexion.")); }
        goto fin;
    }
    sort_by_ms(ord, ms, nok);
    {   // latencia: 5 muestras contra el servidor mas rapido (la primera ya la tenemos)
        int b = ord[0]; double s[5]; int ns = 1; s[0] = ms[b];
        for (int i = 1; i < 5 && !NT.cancel; i++) {
            SDL_Delay(60); double t; int fd = open_conn(&ip[b], SRV[b].port, 3000, &t);
            if (fd >= 0) { close(fd); s[ns++] = t; }
        }
        double sum = 0, jit = 0; for (int i = 0; i < ns; i++) sum += s[i];
        for (int i = 1; i < ns; i++) jit += fabs(s[i] - s[i - 1]);
        NT.ping_ms = sum / ns; NT.jitter_ms = ns > 1 ? jit / (ns - 1) : 0;
        snprintf(NT.ping_server, sizeof NT.ping_server, "%s", SRV[b].host);
        NT.ping_state = NTS_OK;
    }
    // ---- descarga ----
    NT.phase = NT_DOWN;
    for (int k = 0, tries = 0; k < nok && tries < 3 && !NT.cancel; k++, tries++) {
        int i = ord[k]; Ep ep; memset(&ep, 0, sizeof ep);
        snprintf(ep.host, sizeof ep.host, "%s", SRV[i].host); ep.port = SRV[i].port; snprintf(ep.path, sizeof ep.path, "%s", SRV[i].down);
        ep.ip = ip[i]; ep.has_ip = 1;
        NT.d[0].state = NTS_RUN; snprintf(NT.d[0].server, sizeof NT.d[0].server, "%s", ep.host); NT.d[0].target = target; NT.d[0].bytes = 0;
        char err[100] = ""; long long clen = -1;
        if (probe_down(&ep, &clen, err, sizeof err)) { NT.d[0].state = NTS_ERR; snprintf(NT.d[0].note, sizeof NT.d[0].note, "%s", err); continue; }
        run_dir(NT_DIR_DOWN, &ep, target, 4, clen > 0 ? (uint64_t)clen : 0);
        if (NT.d[0].state == NTS_OK || NT.cancel) break;
    }
    if (NT.d[0].state == NTS_RUN) NT.d[0].state = NTS_ERR;
    // ---- subida ----
    NT.phase = NT_UP;
    for (int k = 0, tries = 0; k < nok && tries < 3 && !NT.cancel; k++) {
        int i = ord[k]; if (!SRV[i].up) continue;
        tries++;
        Ep ep; memset(&ep, 0, sizeof ep);
        snprintf(ep.host, sizeof ep.host, "%s", SRV[i].host); ep.port = SRV[i].port; snprintf(ep.path, sizeof ep.path, "%s", SRV[i].up);
        ep.ip = ip[i]; ep.has_ip = 1;
        run_dir(NT_DIR_UP, &ep, target, 3, 0);
        if (NT.d[1].state == NTS_OK || NT.cancel) break;
    }
    if (NT.d[1].state == NTS_PEND && !NT.cancel) { NT.d[1].state = NTS_ERR; snprintf(NT.d[1].note, sizeof NT.d[1].note, TR("Ningun servidor de subida disponible.")); }
    if (NT.d[1].state == NTS_RUN) NT.d[1].state = NTS_ERR;
fin:
    NT.phase = NT_IDLE; NT.run = 0;
    return 0;
}

void nettest_start(int size_mb) {
    if (NT.run) return;
    memset((void *)&NT, 0, sizeof NT);
    NT.run = 1; NT.phase = NT_PING;
    SDL_Thread *t = SDL_CreateThread(nt_thread, "nettest", (void *)(intptr_t)size_mb);
    if (t) SDL_DetachThread(t); else nt_thread((void *)(intptr_t)size_mb);
}
