// UTools - gestor de juegos y WUP para Wii U (Aroma + Mocha)
// Creditos y agradecimientos a los proyectos y personas en los que se apoya: ver CREDITS.md / CREDITS.es.md
// Requiere Aroma con Mocha (acceso a MLC/USB) y devkitPro con wut, SDL2, SDL2_ttf, SDL2_image y libmocha.
#define _GNU_SOURCE
#ifdef UTOOLS_PREVIEW
#include "preview_stubs.h"
#else
#include <coreinit/mcp.h>
#include <coreinit/memory.h>
#include <coreinit/filesystem_fsa.h>
#include <vpad/input.h>
#include <padscore/kpad.h>
#include <padscore/wpad.h>
#include <mocha/mocha.h>
#include <mocha/fsa.h>
#endif
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include "logo_png.h"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include "vfs.h"
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <ctype.h>
#include <stdarg.h>
#include "rawfs.h"
#include "nettest.h"
#include "ftp.h"
#include "lang.h"

#define W 1280
#define H 720
#define MAXT 600
#define APPDIR  "sd:/wiiu/apps/Utools"
#define CFGFILE "sd:/wiiu/apps/Utools/sd_mode.txt"

// ---------- entrada ----------
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_A = 16, K_B = 32, K_X = 64, K_Y = 128, K_PLUS = 256 };

// ---------- tactil (pantalla del GamePad, 1280x720) ----------
// rt_*: ultimo estado leido del panel tactil. touch_update() lo convierte en toque/arrastre cada fotograma.
// Los widgets (botones, filas, celdas) llaman a t_tap()/t_down() mientras se dibujan; al tocarlos generan "teclas
// virtuales" (vk) que se mezclan con las del mando, asi la logica de cada pantalla es la misma con mando o con dedo.
static bool rt_down; static int rt_x, rt_y;
typedef struct { bool down, was, tap, drag; int x, y, sx, sy, ly, acc; } Touch;
static Touch g_tc; static bool g_ui_on = true; static uint32_t g_vk;
static bool pt_in(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }
static void touch_update(void) {
    Touch *t = &g_tc; bool d = rt_down; t->tap = false;
    if (d) {
        if (!t->was) { t->sx = rt_x; t->sy = rt_y; t->ly = rt_y; t->acc = 0; t->drag = false; }
        t->x = rt_x; t->y = rt_y;
        if (abs(t->x - t->sx) > 18 || abs(t->y - t->sy) > 18) t->drag = true;
        if (t->drag) { t->acc += t->y - t->ly; }
        t->ly = t->y;
    } else if (t->was && !t->drag) t->tap = true;      // dedo levantado sin haberse arrastrado = toque
    t->down = d; t->was = d;
}
static bool t_down(int x, int y, int w, int h) { return g_ui_on && g_tc.down && !g_tc.drag && pt_in(g_tc.sx, g_tc.sy, x, y, w, h) && pt_in(g_tc.x, g_tc.y, x, y, w, h); }
static bool t_tap(int x, int y, int w, int h) {
    if (!g_ui_on || !g_tc.tap) return false;
    if (pt_in(g_tc.sx, g_tc.sy, x, y, w, h) && pt_in(g_tc.x, g_tc.y, x, y, w, h)) { g_tc.tap = false; return true; }
    return false;
}
static bool t_tap_out(int x, int y, int w, int h) {   // toque fuera de un dialogo
    if (!g_ui_on || !g_tc.tap) return false;
    if (!pt_in(g_tc.sx, g_tc.sy, x, y, w, h) && !pt_in(g_tc.x, g_tc.y, x, y, w, h)) { g_tc.tap = false; return true; }
    return false;
}
// Arrastre vertical que empezo dentro del rectangulo: devuelve cuantos "pasos" de step px hay que desplazar (+ = hacia abajo).
static int t_drag_steps(int x, int y, int w, int h, int step) {
    if (!g_ui_on || !g_tc.down || !g_tc.drag || !pt_in(g_tc.sx, g_tc.sy, x, y, w, h)) return 0;
    int n = -g_tc.acc / step; if (n) g_tc.acc += n * step;
    return n;
}
static void vk(uint32_t k) { g_vk |= k; }
static uint32_t vk_take(void) { uint32_t v = g_vk; g_vk = 0; return v; }

// Ultimo estado de cada mando, para la prueba de mandos (KPADRead consume las muestras, por eso se guardan aqui).
static VPADStatus pad_v; static bool pad_von;
static KPADStatus pad_k[4]; static bool pad_on[4]; static int pad_ext[4];
static uint32_t read_hold(void) {
    uint32_t h = 0;
    VPADStatus v; VPADReadError e;
    int got = VPADRead(VPAD_CHAN_0, &v, 1, &e);
    if (e == VPAD_READ_INVALID_CONTROLLER) pad_von = false;
    if (got > 0 && e == VPAD_READ_SUCCESS) {
        pad_v = v; pad_von = true;
        uint32_t b = v.hold;
        if (b & VPAD_BUTTON_UP) h |= K_UP;     if (b & VPAD_BUTTON_DOWN) h |= K_DOWN;
        if (b & VPAD_BUTTON_LEFT) h |= K_LEFT; if (b & VPAD_BUTTON_RIGHT) h |= K_RIGHT;
        if (b & VPAD_BUTTON_A) h |= K_A;       if (b & VPAD_BUTTON_B) h |= K_B;
        if (b & VPAD_BUTTON_X) h |= K_X;       if (b & VPAD_BUTTON_Y) h |= K_Y;
        if (b & VPAD_BUTTON_PLUS) h |= K_PLUS;
        if (v.leftStick.y > 0.6f) h |= K_UP;   if (v.leftStick.y < -0.6f) h |= K_DOWN;
        if (v.leftStick.x > 0.6f) h |= K_RIGHT; if (v.leftStick.x < -0.6f) h |= K_LEFT;
        VPADTouchData tp; VPADGetTPCalibratedPointEx(VPAD_CHAN_0, VPAD_TP_1280X720, &tp, &v.tpNormal);
        if (!tp.touched) rt_down = false;
        else if (!(tp.validity & (VPAD_INVALID_X | VPAD_INVALID_Y))) { rt_down = true; rt_x = tp.x; rt_y = tp.y; }
    }
    for (int ch = 0; ch < 4; ch++) {
        WPADExtensionType ext;
        if (WPADProbe((WPADChan)ch, &ext) != 0) { pad_on[ch] = false; continue; }
        if (!pad_on[ch] || pad_ext[ch] != (int)ext) { memset(&pad_k[ch], 0, sizeof pad_k[ch]); pad_on[ch] = true; pad_ext[ch] = (int)ext; }
        KPADStatus k;
        if (KPADRead((WPADChan)ch, &k, 1) > 0) {
            pad_k[ch] = k;
            if (ext == WPAD_EXT_PRO_CONTROLLER) {
                uint32_t b = k.pro.hold;
                if (b & WPAD_PRO_BUTTON_UP) h |= K_UP;     if (b & WPAD_PRO_BUTTON_DOWN) h |= K_DOWN;
                if (b & WPAD_PRO_BUTTON_LEFT) h |= K_LEFT; if (b & WPAD_PRO_BUTTON_RIGHT) h |= K_RIGHT;
                if (b & WPAD_PRO_BUTTON_A) h |= K_A;       if (b & WPAD_PRO_BUTTON_B) h |= K_B;
                if (b & WPAD_PRO_BUTTON_X) h |= K_X;       if (b & WPAD_PRO_BUTTON_Y) h |= K_Y;
                if (b & WPAD_PRO_BUTTON_PLUS) h |= K_PLUS;
                if (k.pro.leftStick.y > 0.6f) h |= K_UP;   if (k.pro.leftStick.y < -0.6f) h |= K_DOWN;
                if (k.pro.leftStick.x > 0.6f) h |= K_RIGHT; if (k.pro.leftStick.x < -0.6f) h |= K_LEFT;
            }
        }
    }
    return h;
}

static uint32_t get_keys(void) {
    static uint32_t prev = 0, prevrep = 0; static uint32_t t0 = 0, tl = 0;
    uint32_t h = read_hold(); touch_update(); uint32_t t = h & ~prev, rep = h & (K_UP | K_DOWN | K_LEFT | K_RIGHT), now = SDL_GetTicks();
    if (rep) {
        if (rep != prevrep) { t0 = tl = now; }
        else if (now - t0 > 400 && now - tl > 90) { t |= rep; tl = now; }
    }
    prev = h; prevrep = rep;
    return t;
}

// ---------- dibujo (tema blanco, colores Wii U) ----------
typedef SDL_Color Col;
static SDL_Renderer *R; static TTF_Font *F_XS, *F_S, *F_M, *F_L, *F_XL;
// Colores fijos (iguales en los dos temas) y colores del tema (se cambian con apply_theme).
static const Col C_WHITE = {255, 255, 255, 255}, C_ACC = {0, 154, 199, 255}, C_ACC2 = {70, 200, 235, 255}, C_SEL = {0, 160, 210, 255},
                 C_OK = {61, 179, 107, 255}, C_BAD = {229, 72, 77, 255}, C_WARN = {242, 163, 58, 255},
                 C_DANGER = {214, 66, 76, 255}, C_SELDIM = {222, 243, 252, 255};     // C_SELDIM: texto claro sobre fondo azul
static Col C_TXT = {52, 60, 70, 255}, C_DIM = {135, 145, 156, 255}, C_CARD2 = {240, 244, 247, 255}, C_LINE = {221, 227, 232, 255}, C_TRACK = {226, 232, 238, 255},
           C_CARDBG = {255, 255, 255, 255}, C_PRESS = {222, 243, 252, 255}, C_BG1 = {251, 253, 254, 255}, C_BG2 = {226, 235, 242, 255},
           C_HDR = {255, 255, 255, 255}, C_ICBG = {222, 243, 252, 255}, C_PLATE = {236, 243, 248, 255}, C_PLATESEL = {214, 238, 250, 255};
static bool g_dark;
static void apply_theme(bool dark) {
    g_dark = dark;
    if (dark) {
        C_TXT = (Col){232, 238, 244, 255}; C_DIM = (Col){152, 164, 178, 255}; C_CARD2 = (Col){52, 62, 76, 255}; C_LINE = (Col){66, 78, 94, 255}; C_TRACK = (Col){60, 70, 84, 255};
        C_CARDBG = (Col){37, 45, 57, 255}; C_PRESS = (Col){48, 64, 82, 255}; C_BG1 = (Col){25, 30, 39, 255}; C_BG2 = (Col){15, 19, 26, 255};
        C_HDR = (Col){30, 37, 48, 255}; C_ICBG = (Col){36, 68, 86, 255}; C_PLATE = (Col){49, 59, 73, 255}; C_PLATESEL = (Col){30, 78, 100, 255};
    } else {
        C_TXT = (Col){52, 60, 70, 255}; C_DIM = (Col){135, 145, 156, 255}; C_CARD2 = (Col){240, 244, 247, 255}; C_LINE = (Col){221, 227, 232, 255}; C_TRACK = (Col){226, 232, 238, 255};
        C_CARDBG = (Col){255, 255, 255, 255}; C_PRESS = (Col){222, 243, 252, 255}; C_BG1 = (Col){251, 253, 254, 255}; C_BG2 = (Col){226, 235, 242, 255};
        C_HDR = (Col){255, 255, 255, 255}; C_ICBG = (Col){222, 243, 252, 255}; C_PLATE = (Col){236, 243, 248, 255}; C_PLATESEL = (Col){214, 238, 250, 255};
    }
}

static void col(Col c) { SDL_SetRenderDrawColor(R, c.r, c.g, c.b, c.a); }
static Col lerp(Col a, Col b, float t) {
    if (t < 0) t = 0; if (t > 1) t = 1;
    return (Col){(Uint8)(a.r + (b.r - a.r) * t), (Uint8)(a.g + (b.g - a.g) * t), (Uint8)(a.b + (b.b - a.b) * t), 255};
}

// Esquinas con antialiasing: una mascara blanca 2r x 2r por radio, teñida con color/alpha al dibujarla.
static SDL_Texture *corner_tex[80];
static SDL_Texture *get_corner(int r) {
    if (r < 1 || r >= 80) return NULL;
    if (corner_tex[r]) return corner_tex[r];
    int d = 2 * r;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, d, d, 32, SDL_PIXELFORMAT_RGBA32); if (!s) return NULL;
    for (int y = 0; y < d; y++) for (int x = 0; x < d; x++) {
        int cnt = 0;
        for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
            float fx = x + (sx + 0.5f) / 4 - r, fy = y + (sy + 0.5f) / 4 - r;
            if (fx * fx + fy * fy <= (float)(r * r)) cnt++;
        }
        ((uint32_t *)((uint8_t *)s->pixels + y * s->pitch))[x] = SDL_MapRGBA(s->format, 255, 255, 255, (Uint8)(255 * cnt / 16));
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(R, s); SDL_FreeSurface(s);
    if (t) SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return corner_tex[r] = t;
}
static void rrect(int x, int y, int w, int h, int r, Col c) {
    if (w <= 0 || h <= 0) return;
    if (r * 2 > h) r = h / 2; if (r * 2 > w) r = w / 2;
    SDL_Texture *t = r > 0 ? get_corner(r) : NULL;
    col(c);
    if (!t) { SDL_Rect f = {x, y, w, h}; SDL_RenderFillRect(R, &f); return; }
    SDL_Rect m = {x + r, y, w - 2 * r, h}, l = {x, y + r, r, h - 2 * r}, rt = {x + w - r, y + r, r, h - 2 * r};
    SDL_RenderFillRect(R, &m); if (l.h > 0) { SDL_RenderFillRect(R, &l); SDL_RenderFillRect(R, &rt); }
    SDL_SetTextureColorMod(t, c.r, c.g, c.b); SDL_SetTextureAlphaMod(t, c.a);
    SDL_Rect s1 = {0, 0, r, r}, s2 = {r, 0, r, r}, s3 = {0, r, r, r}, s4 = {r, r, r, r};
    SDL_Rect d1 = {x, y, r, r}, d2 = {x + w - r, y, r, r}, d3 = {x, y + h - r, r, r}, d4 = {x + w - r, y + h - r, r, r};
    SDL_RenderCopy(R, t, &s1, &d1); SDL_RenderCopy(R, t, &s2, &d2); SDL_RenderCopy(R, t, &s3, &d3); SDL_RenderCopy(R, t, &s4, &d4);
}
// Tarjeta con sombra suave (capas translucidas) y borde fino.
static void card(int x, int y, int w, int h, int r, Col fill) {
    for (int i = 5; i >= 1; i--) rrect(x - i, y - i + 4, w + 2 * i, h + 2 * i, r + i, (Col){20, 60, 90, 6});
    rrect(x - 1, y - 1, w + 2, h + 2, r + 1, C_LINE);
    rrect(x, y, w, h, r, fill);
}

// Contorno de seleccion: azul algo mas claro que el de la interfaz, con una separacion para que no se mezcle con lo azul.
static const Col C_FOCUS = {72, 184, 236, 255};
static void focus_ring(int x, int y, int w, int h, int r, Col c) {
    rrect(x - 7, y - 7, w + 14, h + 14, r + 7, c);
    rrect(x - 3, y - 3, w + 6, h + 6, r + 3, C_CARDBG);
}

// Cache de texto: renderizar TTF cada fotograma es lo que hace lenta una interfaz con muchos textos.
typedef struct { TTF_Font *f; uint32_t c; char s[264]; SDL_Texture *t; int w, h; uint32_t use; } TC;
static TC tcache[320]; static uint32_t tclock;
static void txt(TTF_Font *f, const char *s, int x, int y, Col c, int al) {
    if (!s || !*s) return;
    s = TR(s);   // idioma: traduce textos fijos completos
    uint32_t pc = (c.r << 24) | (c.g << 16) | (c.b << 8) | c.a; TC *e = NULL;
    for (int i = 0; i < 320; i++) if (tcache[i].t && tcache[i].f == f && tcache[i].c == pc && !strcmp(tcache[i].s, s)) { e = &tcache[i]; break; }
    if (!e) {
        int slot = 0; uint32_t best = 0xFFFFFFFF;
        for (int i = 0; i < 320; i++) { if (!tcache[i].t) { slot = i; best = 0; break; } if (tcache[i].use < best) { best = tcache[i].use; slot = i; } }
        e = &tcache[slot]; if (e->t) { SDL_DestroyTexture(e->t); e->t = NULL; }
        SDL_Surface *sf = TTF_RenderUTF8_Blended(f, s, c); if (!sf) return;
        e->t = SDL_CreateTextureFromSurface(R, sf); e->w = sf->w; e->h = sf->h; SDL_FreeSurface(sf);
        if (!e->t) return;
        e->f = f; e->c = pc; snprintf(e->s, sizeof e->s, "%s", s);
    }
    e->use = ++tclock;
    SDL_Rect d = {al == 1 ? x - e->w / 2 : (al == 2 ? x - e->w : x), y, e->w, e->h};
    SDL_RenderCopy(R, e->t, NULL, &d);
}
static int tw(TTF_Font *f, const char *s) { s = TR(s); int w = 0, h = 0; TTF_SizeUTF8(f, s, &w, &h); return w; }
// Barra de progreso: pista, relleno con degradado y extremos redondos, brillo y (opcional) reflejo animado.
static void bar(int x, int y, int w, int h, double frac, Col c1, Col c2, bool animate) {
    if (frac < 0) frac = 0; if (frac > 1) frac = 1;
    int r = h / 2;
    rrect(x - 1, y - 1, w + 2, h + 2, r + 1, C_LINE);
    rrect(x, y, w, h, r, C_TRACK);
    int fw = (int)(w * frac); if (frac > 0 && fw < h) fw = h;
    if (fw <= 0) return;
    if (fw <= 2 * r) rrect(x, y, fw, h, r, c1);
    else {
        rrect(x, y, 2 * r, h, r, lerp(c1, c2, (float)r / w));
        rrect(x + fw - 2 * r, y, 2 * r, h, r, lerp(c1, c2, (float)(fw - r) / w));
        for (int px = r; px < fw - r; px += 3) {
            int cw = fw - r - px < 3 ? fw - r - px : 3; col(lerp(c1, c2, (float)px / w));
            SDL_Rect q = {x + px, y, cw, h}; SDL_RenderFillRect(R, &q);
        }
        if (animate) {
            SDL_Rect clip = {x + r, y, fw - 2 * r, h}; SDL_RenderSetClipRect(R, &clip);
            int bx = x + r - 90 + (int)((SDL_GetTicks() / 5) % (uint32_t)(fw + 60));
            for (int q = 0; q < 6; q++) rrect(bx + q * 9, y, 9, h, 0, (Col){255, 255, 255, (Uint8)(10 + (q < 3 ? q : 5 - q) * 12)});
            SDL_RenderSetClipRect(R, NULL);
        }
    }
    if (h >= 12 && fw > h) rrect(x + r / 2 + 1, y + 2, fw - r - 2, h / 2 - 2, (h / 2 - 2) / 2, (Col){255, 255, 255, 64});   // brillo
}

// ---------- sonido (generado por codigo, sin archivos) ----------
// Abrir el audio de la app tambien hace que la consola deje de reproducir su musica/sonido de fondo.
static SDL_AudioDeviceID g_adev; static int16_t *g_snd[3]; static int g_sndn[3]; static bool g_sound = true;
enum { SND_MOVE, SND_OK, SND_BACK };
static void snd_make(int id, float f0, float f1, int ms, float amp) {
    int n = 48000 * ms / 1000; int16_t *b = (int16_t *)malloc((size_t)n * 4); if (!b) return; double ph = 0;
    for (int i = 0; i < n; i++) {
        float t = (float)i / n, f = f0 + (f1 - f0) * t; ph += 6.2831853 * f / 48000.0;
        float env = (i < 96 ? i / 96.0f : 1.0f) * expf(-5.0f * t), v = (sinf((float)ph) + 0.25f * sinf(2.0f * (float)ph)) * env * amp;
        int16_t sm = (int16_t)(v * 32000.0f); b[2 * i] = sm; b[2 * i + 1] = sm;
    }
    g_snd[id] = b; g_sndn[id] = n;
}
static void snd_init(void) {
    SDL_AudioSpec want, have; SDL_zero(want); want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    g_adev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0); if (!g_adev) return;
    snd_make(SND_MOVE, 1500, 1100, 30, 0.20f); snd_make(SND_OK, 700, 1050, 95, 0.26f); snd_make(SND_BACK, 920, 600, 85, 0.24f);
    SDL_PauseAudioDevice(g_adev, 0);
}
static void snd_play(int id) {
    if (!g_adev || !g_sound || !g_snd[id]) return;
    SDL_ClearQueuedAudio(g_adev); SDL_QueueAudio(g_adev, g_snd[id], (uint32_t)g_sndn[id] * 4);
}
static SDL_Texture *g_logo;                       // logo de UTools (incrustado en logo_png.h)
// ---------- componentes de interfaz ----------
static int fh(TTF_Font *f) { return TTF_FontHeight(f); }
// ---------- fuentes de cualquier tamano y bloques de texto que SIEMPRE se ven completos ----------
// tblock() elige el tamano de letra mas grande (entre mx y mn) con el que todo el texto cabe en w x h, partiendo en lineas si hace falta.
// Nada se recorta con "..." ni se sale de su recuadro. El resultado se guarda en una cache para no recalcularlo en cada fotograma.
static void *g_fd; static uint32_t g_fsz;
static TTF_Font *g_fc[2][64];                                   // [negrita][tamano]
static TTF_Font *fnt(int size, bool bold) {
    if (size < 8) size = 8; if (size > 63) size = 63;
    TTF_Font **pf = &g_fc[bold ? 1 : 0][size];
    if (!*pf) {
        if (!g_fd) return F_S;
        *pf = TTF_OpenFontRW(SDL_RWFromConstMem(g_fd, g_fsz), 0, size); if (!*pf) return F_S;
        if (bold) TTF_SetFontStyle(*pf, TTF_STYLE_BOLD);
    }
    return *pf;
}
static int fsz_of(TTF_Font *f) { return f == F_XS ? 19 : f == F_S ? 22 : f == F_M ? 28 : f == F_L ? 36 : 48; }
#define MAXL 12
// Parte s en lineas de ancho <= maxw (por palabras; si una palabra no cabe, por caracteres). Devuelve el numero de lineas (MAXL + 1 si no caben).
static int wrap_lines(TTF_Font *f, const char *s, int maxw, int *ls, int *ll) {
    int n = 0, len = (int)strlen(s), pos = 0; char buf[272];
    while (pos < len) {
        while (pos < len && s[pos] == ' ') pos++;
        if (pos >= len) break;
        if (n >= MAXL) return MAXL + 1;
        int end = pos, i = pos;
        while (i < len) {
            int j = i + 1; while (j < len && (s[j] & 0xC0) == 0x80) j++;
            int l = j - pos; if (l >= (int)sizeof buf) break;
            memcpy(buf, s + pos, l); buf[l] = 0;
            if (tw(f, buf) > maxw && end > pos) break;
            end = j; i = j;
        }
        if (end >= len) { ls[n] = pos; ll[n++] = len - pos; break; }
        int brk = -1; for (int q = end; q > pos; q--) if (s[q] == ' ') { brk = q; break; }
        if (brk > pos) { ls[n] = pos; ll[n++] = brk - pos; pos = brk + 1; }
        else { ls[n] = pos; ll[n++] = end - pos; pos = end; }
    }
    return n;
}
typedef struct { uint32_t hs; bool used, b; char s[256]; int w, h, mx, mn, size, n, ls[MAXL], ll[MAXL]; } LC;
static LC lcache[192]; static unsigned lc_rr;
static const LC *layout(const char *s, int w, int h, int mx, int mn, bool bold) {
    uint32_t hs = 2166136261u; for (const char *q = s; *q; q++) hs = (hs ^ (uint8_t)*q) * 16777619u;
    hs ^= (uint32_t)(w * 31 + h * 131 + mx * 7 + mn * 3 + (bold ? 1 : 0));
    int slot = (int)(hs % 192);
    for (int k = 0; k < 4; k++) { LC *c = &lcache[(slot + k) % 192]; if (c->used && c->hs == hs && c->w == w && c->h == h && c->mx == mx && c->mn == mn && c->b == bold && !strncmp(c->s, s, 255)) return c; }
    LC *c = &lcache[(slot + (lc_rr++ & 3)) % 192];
    c->used = true; c->hs = hs; c->b = bold; c->w = w; c->h = h; c->mx = mx; c->mn = mn; snprintf(c->s, sizeof c->s, "%s", s);
    int size = mx, n = 0;
    for (; size >= mn; size--) {
        TTF_Font *f = fnt(size, bold); n = wrap_lines(f, s, w, c->ls, c->ll);
        if (n <= MAXL && n * TTF_FontLineSkip(f) <= h) break;
    }
    if (size < mn) { size = mn; n = wrap_lines(fnt(size, bold), s, w, c->ls, c->ll); if (n > MAXL) n = MAXL; }
    c->size = size; c->n = n; return c;
}
// al: 0 izquierda, 1 centrado, 2 derecha (x/w definen el recuadro). va: 0 arriba, 1 centrado vertical.
static void tblock(const char *s, int x, int y, int w, int h, int mx, int mn, bool bold, Col c, int al, int va) {
    if (!s || !*s) return;
    s = TR(s);
    const LC *l = layout(s, w, h, mx, mn, bold); TTF_Font *f = fnt(l->size, bold); int lh = TTF_FontLineSkip(f);
    int y0 = y + (va == 1 ? (h - l->n * lh) / 2 : 0), ax = al == 1 ? x + w / 2 : (al == 2 ? x + w : x);
    for (int i = 0; i < l->n; i++) {
        char b[272]; int ln = l->ll[i] < 271 ? l->ll[i] : 271; memcpy(b, s + l->ls[i], ln); b[ln] = 0;
        txt(f, b, ax, y0 + i * lh, c, al);
    }
}
static void ctext(TTF_Font *f, const char *s, int x, int y, int w, int h, Col c) {   // centrado en un rectangulo; reduce/parte el texto si no cabe
    tblock(s, x + 4, y, w - 8, h, fsz_of(f), 12, false, c, 1, 1);
}
static void tline(int x1, int y1, int x2, int y2, int t, Col c) {                  // linea gruesa (pictogramas)
    col(c); for (int i = -t / 2; i <= t / 2; i++) { SDL_RenderDrawLine(R, x1 + i, y1, x2 + i, y2); SDL_RenderDrawLine(R, x1, y1 + i, x2, y2 + i); }
}
static void chevron(int cx, int cy, int s, int t, Col c) { tline(cx + s / 2, cy - s, cx - s / 2, cy, t, c); tline(cx - s / 2, cy, cx + s / 2, cy + s, t, c); }
static void chevron_r(int cx, int cy, int s, int t, Col c) { tline(cx - s / 2, cy - s, cx + s / 2, cy, t, c); tline(cx + s / 2, cy, cx - s / 2, cy + s, t, c); }
static Col shade(Col c, float t) { return lerp(c, (Col){0, 20, 40, 255}, t); }

// Pictogramas del menu (dibujados con primitivas; bg = color de fondo de la insignia, para los "huecos").
static void ico(int id, int cx, int cy, Col c, Col bg) {
    switch (id) {
    case 22: {  // trifuerza
        for (int t = 0; t < 3; t++) {
            int tx = t == 0 ? cx : (t == 1 ? cx - 8 : cx + 8), ty = t == 0 ? cy - 11 : cy + 3;
            for (int r = 0; r < 11; r++) { int hw = r * 7 / 10 + 1; col(c); SDL_Rect q = {tx - hw, ty + r, 2 * hw, 1}; SDL_RenderFillRect(R, &q); }
        }
    } break;
    case 23:  // extras: cuadricula con un cuadro desplazado
        rrect(cx - 12, cy - 12, 10, 10, 3, c); rrect(cx + 2, cy - 12, 10, 10, 3, c); rrect(cx - 12, cy + 2, 10, 10, 3, c); rrect(cx + 5, cy + 5, 9, 9, 3, c);
        break;
    case 21:  // idioma: globo terraqueo
        rrect(cx - 12, cy - 12, 24, 24, 12, c); rrect(cx - 10, cy - 10, 20, 20, 10, bg);
        tline(cx - 12, cy, cx + 12, cy, 2, c); tline(cx, cy - 12, cx, cy + 12, 2, c);
        tline(cx - 9, cy - 6, cx + 9, cy - 6, 2, c); tline(cx - 9, cy + 6, cx + 9, cy + 6, 2, c);
        for (int a = 0; a < 16; a++) {
            double a1 = a * 3.14159265 / 8.0, a2 = (a + 1) * 3.14159265 / 8.0;
            tline(cx + (int)(6.0 * cos(a1)), cy + (int)(12.0 * sin(a1)), cx + (int)(6.0 * cos(a2)), cy + (int)(12.0 * sin(a2)), 2, c);
        }
        break;
    case 19: {  // Internet: ondas wifi y un punto
        for (int k = 1; k <= 3; k++) {
            float r = 7.0f * k, px = 0, py = 0;
            for (int i = 0; i <= 8; i++) {
                float a = 3.14159265f * (0.25f + 0.5f * (float)i / 8.0f), x = cx + r * cosf(a), y = cy + 10 - r * sinf(a);
                if (i) tline((int)px, (int)py, (int)x, (int)y, 3, c);
                px = x; py = y;
            }
        }
        rrect(cx - 3, cy + 7, 6, 6, 3, c); break; }
    case 18:  // imagen: marco con montanas y sol
        tline(cx - 15, cy - 11, cx + 15, cy - 11, 3, c); tline(cx - 15, cy + 11, cx + 15, cy + 11, 3, c);
        tline(cx - 15, cy - 11, cx - 15, cy + 11, 3, c); tline(cx + 15, cy - 11, cx + 15, cy + 11, 3, c);
        tline(cx - 15, cy + 8, cx - 5, cy - 2, 3, c); tline(cx - 5, cy - 2, cx + 2, cy + 5, 3, c); tline(cx + 2, cy + 5, cx + 7, cy + 1, 3, c); tline(cx + 7, cy + 1, cx + 15, cy + 8, 3, c);
        rrect(cx + 5, cy - 8, 6, 6, 3, c); break;
    case 17: {  // velocimetro: semicirculo con una aguja
        float px = cx - 15, py = cy + 8;
        for (int i = 1; i <= 10; i++) { float a = 3.14159265f * (1.0f - i / 10.0f); float x = cx + 15 * cosf(a), y = cy + 8 - 15 * sinf(a); tline((int)px, (int)py, (int)x, (int)y, 3, c); px = x; py = y; }
        tline(cx - 15, cy + 8, cx + 15, cy + 8, 3, c); tline(cx, cy + 8, cx + 8, cy - 5, 3, c); break; }
    case 0:   // instalar: flecha hacia una bandeja
        tline(cx, cy - 11, cx, cy + 3, 3, c); tline(cx - 7, cy - 3, cx, cy + 4, 3, c); tline(cx + 7, cy - 3, cx, cy + 4, 3, c);
        tline(cx - 11, cy + 8, cx + 11, cy + 8, 3, c); tline(cx - 11, cy + 2, cx - 11, cy + 8, 3, c); tline(cx + 11, cy + 2, cx + 11, cy + 8, 3, c); break;
    case 1: {  // memoria USB (pendrive) inclinada 45 grados, con el simbolo USB en el cuerpo (mismo estilo de linea que los demas)
#define UP(t, v) (cx + (int)lroundf(((t) + (v)) * 0.7071f)), (cy + (int)lroundf(((v) - (t)) * 0.7071f))
        tline(UP(-13, -7), UP(-13, 7), 3, c); tline(UP(-13, 7), UP(2, 7), 3, c); tline(UP(2, 7), UP(2, -7), 3, c); tline(UP(2, -7), UP(-13, -7), 3, c);   // cuerpo
        tline(UP(2, -5), UP(12, -5), 3, c); tline(UP(12, -5), UP(12, 5), 3, c); tline(UP(12, 5), UP(2, 5), 3, c);                                          // conector
        tline(UP(6, -2), UP(9, -2), 3, c); tline(UP(6, 2), UP(9, 2), 3, c);                                                                               // contactos
        tline(UP(-9, 0), UP(-4, 0), 2, c); { int ux = cx + (int)lroundf(-9 * 0.7071f), uy = cy + (int)lroundf(9 * 0.7071f); rrect(ux - 2, uy - 2, 5, 5, 2, c); }   // simbolo USB
#undef UP
    } break;
    case 2:   // informacion
        rrect(cx - 12, cy - 12, 24, 24, 12, c); rrect(cx - 9, cy - 9, 18, 18, 9, bg);
        rrect(cx - 2, cy - 2, 4, 10, 2, c); rrect(cx - 2, cy - 8, 4, 4, 2, c); break;
    case 3:   // recargar: aro abierto con punta de flecha
        rrect(cx - 12, cy - 12, 24, 24, 12, c); rrect(cx - 9, cy - 9, 18, 18, 9, bg); rrect(cx + 1, cy - 15, 15, 13, 0, bg);
        for (int d = -6; d <= 6; d++) { col(c); SDL_RenderDrawLine(R, cx + 2, cy - 11 + d, cx + 2 + (7 - abs(d)), cy - 11 + d); } break;
    case 5:   // modo oscuro: luna creciente
        rrect(cx - 11, cy - 11, 22, 22, 11, c); rrect(cx - 3, cy - 15, 20, 20, 10, bg); break;
    case 6:   // extraer partidas: flecha que sale de una bandeja
        tline(cx, cy + 3, cx, cy - 11, 3, c); tline(cx - 7, cy - 5, cx, cy - 12, 3, c); tline(cx + 7, cy - 5, cx, cy - 12, 3, c);
        tline(cx - 11, cy + 9, cx + 11, cy + 9, 3, c); tline(cx - 11, cy + 2, cx - 11, cy + 9, 3, c); tline(cx + 11, cy + 2, cx + 11, cy + 9, 3, c); break;
    case 7:   // importar partida: flecha que baja a una bandeja
        tline(cx, cy - 12, cx, cy + 2, 3, c); tline(cx - 7, cy - 4, cx, cy + 3, 3, c); tline(cx + 7, cy - 4, cx, cy + 3, 3, c);
        tline(cx - 11, cy + 9, cx + 11, cy + 9, 3, c); break;
    case 8:   // herramientas: mando
        rrect(cx - 13, cy - 8, 26, 17, 8, c); tline(cx - 8, cy, cx - 2, cy, 3, bg); tline(cx - 5, cy - 3, cx - 5, cy + 3, 3, bg);
        rrect(cx + 3, cy - 4, 4, 4, 2, bg); rrect(cx + 7, cy, 4, 4, 2, bg); break;
    case 10:  // tarjeta SD
        rrect(cx - 10, cy - 13, 20, 26, 4, c); rrect(cx - 7, cy - 10, 14, 20, 2, bg);
        rrect(cx - 5, cy - 9, 3, 8, 1, c); rrect(cx - 1, cy - 9, 3, 8, 1, c); rrect(cx + 3, cy - 9, 3, 8, 1, c); rrect(cx - 5, cy + 3, 10, 4, 1, c); break;
    case 11:  // carpeta
        rrect(cx - 13, cy - 11, 11, 8, 3, c); rrect(cx - 13, cy - 7, 26, 18, 4, c); break;
    case 12:  // papelera
        rrect(cx - 12, cy - 10, 24, 4, 2, c); rrect(cx - 4, cy - 14, 8, 5, 2, c); rrect(cx - 9, cy - 5, 18, 17, 4, c);
        tline(cx - 3, cy - 1, cx - 3, cy + 8, 2, bg); tline(cx + 3, cy - 1, cx + 3, cy + 8, 2, bg); break;
    case 13:  // correcto
        tline(cx - 10, cy + 1, cx - 3, cy + 8, 4, c); tline(cx - 3, cy + 8, cx + 11, cy - 8, 4, c); break;
    case 14:  // cancelar
        tline(cx - 9, cy - 9, cx + 9, cy + 9, 4, c); tline(cx + 9, cy - 9, cx - 9, cy + 9, 4, c); break;
    default:  // salir: flecha que sale de un marco
        tline(cx - 11, cy - 10, cx - 11, cy + 10, 3, c); tline(cx - 11, cy - 10, cx - 3, cy - 10, 3, c); tline(cx - 11, cy + 10, cx - 3, cy + 10, 3, c);
        tline(cx - 3, cy, cx + 11, cy, 3, c); tline(cx + 5, cy - 6, cx + 11, cy, 3, c); tline(cx + 5, cy + 6, cx + 11, cy, 3, c); break;
    }
}

enum { BS_PRI, BS_SEC, BS_DANGER };
static const char *key_glyph(uint32_t k) { return k == K_A ? "A" : k == K_B ? "B" : k == K_X ? "X" : k == K_Y ? "Y" : k == K_PLUS ? "+" : NULL; }
static int btn_width(const char *label, uint32_t key) { return tw(F_S, label) + 40 + (key_glyph(key) ? 40 : 0); }
// Boton: sombra, estados (normal / pulsado / seleccionado con mando / desactivado) y, si tiene tecla, la insignia del boton del mando.
// Devuelve true cuando se toca. Si key != 0 tambien emite esa tecla virtual al tocarlo.
static bool button(int x, int y, int w, int h, const char *label, int style, bool en, bool focus, uint32_t key) {
    bool pr = en && t_down(x, y, w, h), hit = en && t_tap(x, y, w, h);
    Col fill = style == BS_PRI ? C_SEL : style == BS_DANGER ? C_DANGER : C_CARD2;
    Col tc = style == BS_SEC ? C_TXT : C_WHITE;
    if (!en) { fill = C_TRACK; tc = C_DIM; }
    if (pr) fill = shade(fill, 0.14f);
    if (focus && en) focus_ring(x, y, w, h, h / 2 > 18 ? 18 : h / 2, C_FOCUS);
    if (en && style != BS_SEC) for (int i = 3; i >= 1; i--) rrect(x - i, y - i + 3 + (pr ? 0 : 1), w + 2 * i, h + 2 * i, h / 2 > 20 ? 20 : h / 2, (Col){20, 60, 90, 7});
    rrect(x, y, w, h, h / 2 > 18 ? 18 : h / 2, style == BS_SEC ? C_LINE : fill);
    rrect(x + 1, y + 1, w - 2, h - 2, (h / 2 > 18 ? 18 : h / 2) - 1, fill);
    const char *g = key_glyph(key);
    if (g) {
        int d = 30, gx = x + 14, gy = y + (h - d) / 2;
        rrect(gx, gy, d, d, d / 2, style == BS_SEC ? C_LINE : (Col){255, 255, 255, 60});
        txt(F_XS, g, gx + d / 2, gy + (d - fh(F_XS)) / 2, en ? (style == BS_SEC ? C_TXT : C_WHITE) : C_DIM, 1);
        ctext(F_S, label, x + 14 + d + 4, y, w - 14 - d - 4 - 10, h, tc);
    } else ctext(F_S, label, x, y, w, h, tc);
    if (hit && key) vk(key);
    return hit;
}
// Control segmentado de dos opciones (p. ej. destino de instalacion). Devuelve 0/1 si se toco una opcion, -1 si no.
static int seg2(int x, int y, int w, int h, const char *a, const char *b, int sel, bool en) {
    int r = -1, sw = w / 2;
    rrect(x, y, w, h, h / 2, C_LINE); rrect(x + 1, y + 1, w - 2, h - 2, h / 2 - 1, C_CARD2);
    for (int i = 0; i < 2; i++) {
        int sx = x + 3 + i * (sw - 3), ww = sw - 3 + (i ? 0 : 0); bool on = i == sel, pr = en && t_down(sx, y, ww, h);
        if (on) rrect(sx, y + 3, ww, h - 6, (h - 6) / 2, en ? (pr ? shade(C_SEL, 0.14f) : C_SEL) : C_DIM);
        ctext(F_S, i ? b : a, sx, y, ww, h, on ? C_WHITE : (en ? C_TXT : C_DIM));
        if (en && t_tap(sx, y, ww, h)) r = i;
    }
    return r;
}
// Tarjeta de lista (fila seleccionable). Devuelve true al tocarla.
static bool row_card(int x, int y, int w, int h, bool sel) {
    bool pr = t_down(x, y, w, h);
    card(x, y, w, h, 18, sel ? C_FOCUS : (pr ? C_PRESS : C_CARDBG));
    if (sel) { rrect(x + 4, y + 4, w - 8, h - 8, 14, C_WHITE); rrect(x + 6, y + 6, w - 12, h - 12, 12, C_SEL); }
    return t_tap(x, y, w, h);
}
// Opcion de menu: insignia con pictograma a la izquierda, titulo en negrita, descripcion debajo y flecha a la derecha.
// style: 0 = normal (azul), 1 = peligro (rojo), 2 = neutra (gris). Devuelve true al tocarla.
static bool opt_row(int x, int y, int w, int h, int icon, const char *title, const char *desc, bool sel, int style) {
    bool pr = t_down(x, y, w, h);
    Col acc = style == 1 ? C_DANGER : style == 2 ? C_DIM : C_SEL;
    Col ring = style == 1 ? (Col){240, 120, 126, 255} : C_FOCUS;
    int r = 22;
    card(x, y, w, h, r, sel ? ring : (pr ? C_PRESS : C_CARDBG));
    if (sel) { rrect(x + 4, y + 4, w - 8, h - 8, r - 4, C_WHITE); rrect(x + 6, y + 6, w - 12, h - 12, r - 6, acc); }
    int bd = h - 32; if (bd > 72) bd = 72;
    int bx = x + 22, by = y + (h - bd) / 2;
    Col bgc = sel ? shade(acc, 0.22f) : (style == 1 ? (Col){252, 230, 232, 255} : style == 2 ? C_CARD2 : C_ICBG);
    rrect(bx, by, bd, bd, 18, bgc);
    ico(icon, bx + bd / 2, by + bd / 2, sel ? C_WHITE : acc, bgc);
    int tx = bx + bd + 22, tr = x + w - 72, hasd = desc && *desc;
    int th = hasd ? h * 45 / 100 : h - 16, ty = hasd ? y + h * 15 / 100 : y + 8;
    tblock(title, tx, ty, tr - tx, th, 32, 18, true, sel ? C_WHITE : C_TXT, 0, 1);
    if (hasd) tblock(desc, tx, ty + th, tr - tx, h * 30 / 100, 22, 13, false, sel ? C_SELDIM : C_DIM, 0, 1);
    chevron_r(x + w - 38, y + h / 2, 9, 4, sel ? C_WHITE : (style == 1 ? C_DANGER : C_ACC));
    return t_tap(x, y, w, h);
}
static void scrollbar(int x, int y, int h, int total, int vis, int top) {
    if (total <= vis) return;
    rrect(x, y, 6, h, 3, C_TRACK); int hh = h * vis / total; if (hh < 28) hh = 28;
    rrect(x, y + (h - hh) * top / (total - vis), 6, hh, 3, C_ACC);
}


// Cabecera: logo o boton "atras" (tactil), titulo y subtitulo.
static void header(const char *title, const char *sub, bool back) {
    for (int y = 0; y < H; y += 4) { col(lerp(C_BG1, C_BG2, (float)y / H)); SDL_Rect r = {0, y, W, 4}; SDL_RenderFillRect(R, &r); }
    for (int i = 0; i < 6; i++) { col((Col){20, 60, 90, 8}); SDL_Rect sh = {0, 100 + i, W, 1}; SDL_RenderFillRect(R, &sh); }
    col(C_HDR); SDL_Rect hd = {0, 0, W, 100}; SDL_RenderFillRect(R, &hd);
    for (int x = 0; x < W; x += 4) { col(lerp(C_ACC, C_ACC2, (float)x / W)); SDL_Rect ln = {x, 96, 4, 4}; SDL_RenderFillRect(R, &ln); }
    if (back) {
        bool pr = t_down(24, 14, 80, 72);
        rrect(40, 22, 54, 54, 16, C_LINE); rrect(41, 23, 52, 52, 15, pr ? shade(C_CARD2, 0.1f) : C_CARD2);
        chevron(70, 49, 10, 4, C_ACC);
        if (t_tap(24, 14, 80, 72)) vk(K_B);
    } else if (g_logo) { SDL_Rect lg = {37, 19, 60, 60}; SDL_RenderCopy(R, g_logo, NULL, &lg); }
    else { rrect(40, 22, 54, 54, 15, C_ACC); txt(F_L, "U", 67, 28, C_WHITE, 1); }
    bool hs = sub && *sub;
    txt(F_XL, title, 112, hs ? 8 : 17, C_TXT, 0); if (hs) tblock(sub, 114, 62, W - 140, 32, 22, 13, false, C_DIM, 0, 0);
}
static void background(const char *title, const char *sub) { header(title, sub, false); }

// Barra inferior: botones tactiles con la insignia del boton del mando, alineados a la derecha; texto de ayuda a la izquierda.
typedef struct { const char *label; uint32_t key; int style; bool en; } FB;
#define FOOT_H 84
static void footer_bar(const FB *b, int n, const char *hint) {
    col(C_HDR); SDL_Rect f = {0, H - FOOT_H, W, FOOT_H}; SDL_RenderFillRect(R, &f);
    col(C_LINE); SDL_Rect l = {0, H - FOOT_H, W, 2}; SDL_RenderFillRect(R, &l);
    int total = 0; for (int i = 0; i < n; i++) total += btn_width(b[i].label, b[i].key) + (i ? 14 : 0);
    int x = W - 28 - total, y = H - FOOT_H + 14;
    if (hint && *hint) tblock(hint, 32, H - FOOT_H + 8, x - 92, FOOT_H - 16, 19, 11, false, C_DIM, 0, 1);
    for (int i = 0; i < n; i++) { int w = btn_width(b[i].label, b[i].key); button(x, y, w, 56, b[i].label, b[i].style, b[i].en, false, b[i].key); x += w + 14; }
}

static void busy(const char *msg) {
    background("UTools", TR("No apagues la consola"));
    card(240, 250, 800, 190, 24, C_CARDBG); txt(F_L, msg, W / 2, 292, C_TXT, 1);
    bar(300, 372, 680, 24, 0.55, C_ACC, C_ACC2, true);
    SDL_RenderPresent(R);
}

// ---------- sistema ----------
typedef struct { bool mocha, usb, sd, mlc, fsa, plugin; char dev[40]; int mode, forced; } Sys;   // mode 1 SD fisica, 2 SD emulada, 3 sin SD; forced 0 auto, 1 emulada, 2 fisica
static Sys sys;
static FSAClientHandle g_fsa;      // cliente FSA con permisos de Mocha, abierto durante toda la ejecucion
static bool mounted_ok(const char *m) { char p[32]; snprintf(p, sizeof p, "%s:/", m); DIR *d = opendir(p); if (d) { closedir(d); return true; } return false; }
static bool dir_has(const char *dir, const char *a, const char *b) {
    DIR *d = opendir(dir); if (!d) return false; struct dirent *e; bool ok = false;
    while ((e = readdir(d))) if (strcasestr(e->d_name, a) || strcasestr(e->d_name, b)) { ok = true; break; }
    closedir(d); return ok;
}
static void load_override(void) { FILE *f = fopen(CFGFILE, "r"); if (!f) return; int v = 0; if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 2) sys.forced = v; fclose(f); }
// SD emulada = plugin wafel_usb_partition (variante "partsd"): la primera particion FAT32 del disco hace de SD.
// El sistema la sigue llamando /dev/sdcard01, asi que se detecta por el plugin (en la SD o en la SLC) o por el dispositivo.
static void compute_mode(void) {
    bool dev_usb = sys.fsa && (strstr(sys.dev, "usb") || strstr(sys.dev, "ums") || strstr(sys.dev, "ext"));
    if (!sys.sd) sys.mode = 3;
    else if (sys.forced == 1) sys.mode = 2;
    else if (sys.forced == 2) sys.mode = 1;
    else sys.mode = (sys.plugin || dev_usb) ? 2 : 1;
}
static void detect(void) {
    memset(&sys, 0, sizeof sys); strcpy(sys.dev, "?");
    sys.mocha = Mocha_InitLibrary() == MOCHA_RESULT_SUCCESS;
    if (!sys.mocha) return;
    Mocha_MountFS("mlc", NULL, "/vol/storage_mlc01");
    Mocha_MountFS("usb", NULL, "/vol/storage_usb01");
    Mocha_MountFS("sd", NULL, "/vol/external01");
    bool slc = Mocha_MountFS("slc", NULL, "/vol/system_slc") == MOCHA_RESULT_SUCCESS;
    sys.usb = mounted_ok("usb"); sys.sd = mounted_ok("sd"); sys.mlc = mounted_ok("mlc");
    FSAInit(); g_fsa = FSAAddClient(NULL);
    if (g_fsa) {
        Mocha_UnlockFSClientEx(g_fsa);
        FSAVolumeInfo vi; memset(&vi, 0, sizeof vi);
        if (FSAGetVolumeInfo(g_fsa, "/vol/external01", &vi) == FS_ERROR_OK) { snprintf(sys.dev, sizeof sys.dev, "%s", vi.devicePath); sys.fsa = true; }
    }
    // Plugin de SD emulada: 5upartsd.ipx (wafel_usb_partition). Puede estar en la SD (sd:/wiiu/ios_plugins) o en la SLC.
    sys.plugin = dir_has("sd:/wiiu/ios_plugins", "5upartsd", "partsd") || (slc && dir_has("slc:/sys/hax/ios_plugins", "5upartsd", "partsd"));
    load_override(); compute_mode();
}
static const char *mode_txt(void) {
    switch (sys.mode) { case 1: return TR("SD fisica"); case 2: return TR("SD emulada en el disco duro (Stroopwafel)"); default: return TR("Sin SD detectada"); }
}

// ---------- almacenamiento ----------
// No se calcula ningun tamano: cada unidad solo muestra "Correcto" si la consola la tiene montada.
static void fmt_size(uint64_t b, char *out, size_t n) {
    double v = (double)b;
    if (v >= 1099511627776.0) snprintf(out, n, "%.2f TB", v / 1099511627776.0);
    else if (v >= 1073741824.0) snprintf(out, n, "%.1f GB", v / 1073741824.0);
    else if (v >= 1048576.0) snprintf(out, n, "%.0f MB", v / 1048576.0);
    else snprintf(out, n, "%.0f KB", v / 1024.0);
}
// Tarjeta de almacenamiento: nombre, etiqueta y estado.
static void draw_storage_card(int x, int y, int w, const char *label, const char *sub, bool ok) {
    card(x, y, w, 60, 14, C_CARDBG);
    tblock(label, x + 14, y + 5, w - 90, 26, 19, 12, false, C_TXT, 0, 1);
    if (sub && *sub) txt(F_XS, sub, x + w - 14, y + 7, C_ACC, 2);
    rrect(x + 14, y + 38, 12, 12, 6, ok ? C_OK : C_BAD);
    txt(F_XS, ok ? TR("Correcto") : TR("No detectado"), x + 34, y + 32, ok ? C_OK : C_BAD, 0);
}

// ---------- titulos ----------
typedef struct { uint32_t lo; char name[80]; bool usb, saves, upd, dlc; char l1[48], l2[48]; bool wrapped, tried; SDL_Texture *tex; } Title;
static Title T[MAXT], TT[MAXT]; static int nT;
static volatile int nTT, scan_state;   // scan_state: 0 libre, 1 leyendo, 2 listo para adoptar

static void read_name(const char *dev, uint32_t lo, char *out, size_t n) {
    char p[160]; snprintf(p, sizeof p, "%s:/usr/title/00050000/%08x/meta/meta.xml", dev, lo);
    snprintf(out, n, "%08X", lo);
    FILE *f = fopen(p, "rb"); if (!f) return;
    static char buf[16384]; size_t r = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[r] = 0;
    const char *tags[] = {"<longname_es", "<longname_en"};
    for (int i = 0; i < 2; i++) {
        char *s = strstr(buf, tags[i]); if (!s) continue; s = strchr(s, '>'); if (!s) continue; s++;
        char *e = strstr(s, "</"); if (!e || e == s) continue;
        size_t l = e - s; if (l >= n) l = n - 1; memcpy(out, s, l); out[l] = 0;
        for (char *q = out; *q; q++) if (*q == '\n' || *q == '\r') *q = ' ';
        return;
    }
}
static int cmpT(const void *a, const void *b) { return strcasecmp(((Title *)a)->name, ((Title *)b)->name); }
static bool exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

// ---------- partidas guardadas ----------
// Las partidas de un juego viven en usr/save/00050000/<id> del dispositivo donde se guardan: memoria interna (MLC) o disco duro (WFS).
// Tambien se mira la SD por si acaso.
typedef struct { const char *mnt, *vol, *lbl; } SvDev;
static const SvDev SVD[3] = {{"mlc", "/vol/storage_mlc01", "la memoria interna"}, {"usb", "/vol/storage_usb01", "el disco duro (WFS)"}, {"sd", "/vol/external01", "la SD"}};
static char g_ustat[100];                                       // texto de estado de la tarea en segundo plano
#define ustat(...) snprintf(g_ustat, sizeof g_ustat, __VA_ARGS__)
// Las partidas YA NO se buscan al cargar la lista de juegos: se comprueban en un hilo aparte solo para el juego abierto.
static volatile int sp_state; static uint32_t sp_lo; static bool sp_has[3];   // 0 libre, 1 buscando, 2 listo
static int saves_probe_thread(void *arg) {
    uint32_t lo = (uint32_t)(uintptr_t)arg; bool h[3]; char pp[96];
    for (int d = 0; d < 3; d++) { snprintf(pp, sizeof pp, "%s:/usr/save/00050000/%08x", SVD[d].mnt, lo); h[d] = exists(pp); }
    if (lo == sp_lo) { memcpy(sp_has, h, sizeof h); sp_state = 2; }
    return 0;
}
static void saves_probe_start(uint32_t lo) {
    sp_lo = lo; sp_state = 1; memset(sp_has, 0, sizeof sp_has);
    SDL_Thread *t = SDL_CreateThread(saves_probe_thread, "partidas", (void *)(uintptr_t)lo);
    if (t) SDL_DetachThread(t); else saves_probe_thread((void *)(uintptr_t)lo);
}

// Cache de nombres en la SD: leer meta.xml de cada juego es lo lento (sobre todo en el disco WFS), asi que solo se lee
// la primera vez de cada juego. El resto (update, DLC, partidas) se saca listando 5 carpetas, no con un acceso por juego.
#define NAMECACHE APPDIR "/nombres.cache"
typedef struct { uint32_t lo; char dev; char name[80]; } NC;
static NC NCs[MAXT * 2]; static int nNC; static bool nc_dirty;
static void nc_load(void) {
    nNC = 0; nc_dirty = false; FILE *f = fopen(NAMECACHE, "r"); if (!f) return;
    char ln[160];
    while (nNC < MAXT * 2 && fgets(ln, sizeof ln, f)) {
        char *nl = strpbrk(ln, "\r\n"); if (nl) *nl = 0;
        if (strlen(ln) < 12 || ln[1] != '\t' || ln[10] != '\t') continue;
        char *end = NULL; unsigned long v = strtoul(ln + 2, &end, 16); if (end != ln + 10) continue;
        NC *c = &NCs[nNC++]; c->dev = ln[0]; c->lo = (uint32_t)v; snprintf(c->name, sizeof c->name, "%s", ln + 11);
    }
    fclose(f);
}
static void nc_save(void) {
    if (!nc_dirty) return; mkdir(APPDIR, 0777); FILE *f = fopen(NAMECACHE, "w"); if (!f) return;
    for (int i = 0; i < nNC; i++) fprintf(f, "%c\t%08x\t%s\n", NCs[i].dev, NCs[i].lo, NCs[i].name);
    fclose(f); nc_dirty = false;
}
static const char *nc_find(char dev, uint32_t lo) { for (int i = 0; i < nNC; i++) if (NCs[i].lo == lo && NCs[i].dev == dev) return NCs[i].name; return NULL; }
static void nc_add(char dev, uint32_t lo, const char *name) {
    if (nNC >= MAXT * 2) return; NC *c = &NCs[nNC++]; c->dev = dev; c->lo = lo; snprintf(c->name, sizeof c->name, "%s", name); nc_dirty = true;
}
static int cmp_u32(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : (x > y); }
static int list_ids(const char *dir, uint32_t *out, int max) {      // ids de 8 hex de una carpeta, ordenados
    DIR *d = opendir(dir); if (!d) return 0; struct dirent *e; int n = 0;
    while ((e = readdir(d)) && n < max) {
        if (strlen(e->d_name) != 8) continue; char *end = NULL; unsigned long v = strtoul(e->d_name, &end, 16); if (!end || *end) continue;
        out[n++] = (uint32_t)v;
    }
    closedir(d); qsort(out, n, sizeof *out, cmp_u32); return n;
}
static bool in_ids(const uint32_t *a, int n, uint32_t v) { return n > 0 && bsearch(&v, a, n, sizeof *a, cmp_u32) != NULL; }

static int scan_thread(void *arg) {
    (void)arg; nTT = 0; const char *devs[2] = {"mlc", "usb"}; int n = 0;
    static uint32_t upd[2][MAXT], dlc[2][MAXT]; int nu[2] = {0, 0}, nd[2] = {0, 0};
    memset(TT, 0, sizeof TT); nc_load();
    for (int d = 0; d < 2; d++) {
        char base[64]; snprintf(base, sizeof base, "%s:/usr/title/00050000", devs[d]);
        DIR *dir = opendir(base); if (!dir) continue;
        snprintf(base, sizeof base, "%s:/usr/title/0005000e", devs[d]); nu[d] = list_ids(base, upd[d], MAXT);
        snprintf(base, sizeof base, "%s:/usr/title/0005000c", devs[d]); nd[d] = list_ids(base, dlc[d], MAXT);
        struct dirent *e;
        while ((e = readdir(dir)) && n < MAXT) {
            if (strlen(e->d_name) != 8) continue;
            Title *t = &TT[n]; memset(t, 0, sizeof *t); t->lo = (uint32_t)strtoul(e->d_name, NULL, 16); t->usb = d == 1;
            const char *c = nc_find(d ? 'u' : 'm', t->lo);
            if (c) snprintf(t->name, sizeof t->name, "%s", c);
            else {
                read_name(devs[d], t->lo, t->name, sizeof t->name);
                char hx[12]; snprintf(hx, sizeof hx, "%08X", t->lo);
                if (strcmp(t->name, hx)) nc_add(d ? 'u' : 'm', t->lo, t->name);     // si no se pudo leer, no se guarda
            }
            t->upd = in_ids(upd[d], nu[d], t->lo); t->dlc = in_ids(dlc[d], nd[d], t->lo);
            n++; nTT = n;
        }
        closedir(dir);
    }
    nc_save();
    scan_state = 2;
    return 0;
}
static void start_scan(void) {
    if (!sys.mocha || scan_state == 1) return;
    scan_state = 1; nTT = 0;
    SDL_Thread *t = SDL_CreateThread(scan_thread, "juegos", NULL);
    if (t) SDL_DetachThread(t); else scan_thread(NULL);
}
static void free_icons(void) { for (int i = 0; i < nT; i++) { if (T[i].tex) SDL_DestroyTexture(T[i].tex); T[i].tex = NULL; T[i].tried = false; } }
// Cambia la lista visible por la recien leida (solo en el hilo principal), conservando la seleccion.
static int adopt_scan(int cur_lo, bool have_cur, int *sel_out) {
    free_icons();
    nT = nTT; if (nT > MAXT) nT = MAXT;
    memcpy(T, TT, sizeof(Title) * nT); qsort(T, nT, sizeof(Title), cmpT);
    scan_state = 0;
    int sel = *sel_out;
    if (have_cur) for (int i = 0; i < nT; i++) if ((int)T[i].lo == cur_lo) { sel = i; break; }
    if (sel >= nT) sel = nT - 1; if (sel < 0) sel = 0;
    *sel_out = sel; return nT;
}
static void load_icon_tex(Title *t) {
    t->tried = true;
    char p[200]; snprintf(p, sizeof p, "%s:/usr/title/00050000/%08x/meta/iconTex.tga", t->usb ? "usb" : "mlc", t->lo);
    SDL_Surface *s = IMG_Load(p); if (s) { t->tex = SDL_CreateTextureFromSurface(R, s); SDL_FreeSurface(s); }
}

// ---------- archivos ----------
static void rm_rf(const char *path) {
    DIR *d = opendir(path);
    if (!d) { unlink(path); return; }
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[512]; snprintf(p, sizeof p, "%s/%s", path, e->d_name);
        struct stat st; if (stat(p, &st) == 0 && S_ISDIR(st.st_mode)) rm_rf(p); else unlink(p);
    }
    closedir(d); rmdir(path);
}

// Borrado recursivo por FSA (cliente con permisos de Mocha): plan B si el borrado normal deja restos (p. ej. en WFS).
typedef struct { char n[160]; bool dir; } FEnt;
static int fsa_rm_rf(const char *vp, int depth) {
    if (!g_fsa || depth > 12) return -1;
    FEnt *list = (FEnt *)malloc(sizeof(FEnt) * 256); if (!list) return -1;
    for (int pass = 0; pass < 20; pass++) {
        FSADirectoryHandle h = 0;
        if (FSAOpenDir(g_fsa, vp, &h) != FS_ERROR_OK) break;            // no es carpeta (o ya no existe)
        int cnt = 0; FSADirectoryEntry de;
        while (cnt < 256 && FSAReadDir(g_fsa, h, &de) == FS_ERROR_OK) {
            if (!de.name[0] || !strcmp(de.name, ".") || !strcmp(de.name, "..") || strlen(de.name) >= sizeof list[0].n) continue;
            strcpy(list[cnt].n, de.name); list[cnt].dir = (de.info.flags & FS_STAT_DIRECTORY) != 0; cnt++;
        }
        FSACloseDir(g_fsa, h);
        if (!cnt) break;
        for (int i = 0; i < cnt; i++) {
            char sp[512]; snprintf(sp, sizeof sp, "%s/%s", vp, list[i].n);
            if (list[i].dir) fsa_rm_rf(sp, depth + 1); else FSARemove(g_fsa, sp);
        }
    }
    free(list);
    return FSARemove(g_fsa, vp) == FS_ERROR_OK ? 0 : -1;
}
static FILE *g_dlog;
static void dlog(const char *fmt, ...) { if (!g_dlog) return; va_list a; va_start(a, fmt); vfprintf(g_dlog, fmt, a); va_end(a); }
// Busca y borra las partidas del juego en MLC, disco duro (WFS) y SD. Devuelve cuantas carpetas NO se pudieron borrar; *found = encontradas.
static int delete_saves(uint32_t lo, int *found) {
    int left = 0; *found = 0;
    g_dlog = NULL;                                   // ya no se escribe ningun registro en la SD
    dlog("Borrado de partidas del juego 00050000-%08X\n", lo);
    for (int d = 0; d < 3; d++) {
        char base[96]; snprintf(base, sizeof base, "%s:/usr/save/00050000", SVD[d].mnt); ustat(TR("Buscando partidas en %s..."), SVD[d].lbl);
        DIR *dir = opendir(base);
        if (!dir) { dlog("[%s] no hay %s\n", SVD[d].mnt, base); continue; }
        char hits[4][16]; int nh = 0; struct dirent *e;
        while ((e = readdir(dir)) && nh < 4) {          // se recogen primero; no se borra mientras se lista
            if (strlen(e->d_name) != 8) continue;
            char *end = NULL; unsigned long v = strtoul(e->d_name, &end, 16);
            if (end && *end == 0 && (uint32_t)v == lo) snprintf(hits[nh++], sizeof hits[0], "%s", e->d_name);
        }
        closedir(dir);
        if (!nh) dlog("[%s] sin partidas de este juego\n", SVD[d].mnt);
        for (int i = 0; i < nh; i++) {
            char path[160], vp[200]; snprintf(path, sizeof path, "%s/%s", base, hits[i]);
            snprintf(vp, sizeof vp, "%s/usr/save/00050000/%s", SVD[d].vol, hits[i]);
            (*found)++; dlog("[%s] encontrada %s\n", SVD[d].mnt, path);
            rm_rf(path);
            bool gone = !exists(path);
            dlog("   borrado normal: %s\n", gone ? "OK" : "quedaron restos");
            if (!gone) { fsa_rm_rf(vp, 0); gone = !exists(path); dlog("   borrado por FSA: %s\n", gone ? "OK" : "FALLO"); }
            if (!gone) left++;
        }
        if (g_fsa && d < 2) FSAFlushVolume(g_fsa, SVD[d].vol);   // confirma los cambios en el disco (importante en WFS)
    }
    dlog("Resultado: %d encontradas, %d sin borrar\n", *found, left);
    if (g_dlog) { fclose(g_dlog); g_dlog = NULL; }
    return left;
}

// ---------- iconos de los juegos ----------
// El icono que muestra el menu de la Wii U es meta/iconTex.tga (TGA sin comprimir, 32 bits con alfa). Se sustituye por una imagen
// elegida en sd:/iconos (PNG, JPG, BMP o TGA); se guarda una copia del original para poder restaurarlo.
#define ICONDIR "sd:/iconos"
typedef struct { char name[96]; int w, h; } IcoFile;
static IcoFile IFL[300]; static int nIF, isel, itop, ic_dw = 128, ic_dh = 128, ic_tex_idx = -1; static SDL_Texture *ic_tex; static bool cur_bak;
#define IVIS 5
static void icon_path(const Title *t, char *o, size_t n, bool bak) { snprintf(o, n, "%s:/usr/title/00050000/%08x/meta/iconTex.tga%s", t->usb ? "usb" : "mlc", t->lo, bak ? ".bak" : ""); }
static bool bak_exists(const Title *t) { char p[200]; icon_path(t, p, sizeof p, true); return exists(p); }
// Ruta FSA (/vol/...) de una ruta montada (mlc:/..., usb:/..., sd:/...).
static const char *vol_of(const char *p) { return !strncmp(p, "usb:", 4) ? "/vol/storage_usb01" : !strncmp(p, "sd:", 3) ? "/vol/external01" : "/vol/storage_mlc01"; }
static void to_vol(const char *p, char *o, size_t n) { const char *r = strchr(p, ':'); snprintf(o, n, "%s%s", vol_of(p), r ? r + 1 : p); }
static FILE *g_ilog;
static void ilog(const char *fmt, ...) { if (!g_ilog) return; va_list a; va_start(a, fmt); vfprintf(g_ilog, fmt, a); va_end(a); }
// El menu de la Wii U lee el icono con otros permisos que esta app: se dejan lectura/escritura para todos y se confirma en el disco.
static void fix_perm_flush(const char *p) {
    if (!g_fsa) { ilog("sin cliente FSA\n"); return; }
    char v[300]; to_vol(p, v, sizeof v);
    FSError e = FSAChangeMode(g_fsa, v, (FSMode)0x666); ilog("chmod 666 %s -> %d\n", v, (int)e);
    e = FSAFlushVolume(g_fsa, vol_of(p)); ilog("flush %s -> %d\n", vol_of(p), (int)e);
}
static long file_size(const char *p) { struct stat st; return stat(p, &st) == 0 ? (long)st.st_size : -1; }
// Copia a un archivo. Si el destino ya existe con el mismo tamano se sobrescribe EN SITIO (r+b) para no recrearlo y conservar sus permisos.
static bool copy_file(const char *a, const char *b) {
    FILE *f = fopen(a, "rb"); if (!f) return false;
    long sa = file_size(a), sb = file_size(b);
    FILE *g = fopen(b, (sb >= 0 && sb == sa) ? "r+b" : "wb"); if (!g) { fclose(f); return false; }
    static uint8_t buf[65536]; size_t r; bool ok = true;
    while ((r = fread(buf, 1, sizeof buf, f)) > 0) if (fwrite(buf, 1, r, g) != r) { ok = false; break; }
    fclose(f); if (fclose(g) != 0) ok = false; return ok;
}
// Tamano que pide el juego: se lee de la cabecera del iconTex.tga actual (normalmente 128 x 128).
static void icon_target(const Title *t, int *w, int *h, uint8_t *desc) {
    *w = 128; *h = 128; *desc = 0x08;
    char p[200]; icon_path(t, p, sizeof p, true); if (!exists(p)) icon_path(t, p, sizeof p, false);   // si ya hay copia, la original manda
    FILE *f = fopen(p, "rb"); if (!f) return;
    uint8_t b[18];
    if (fread(b, 1, 18, f) == 18) {
        int ow = b[12] | (b[13] << 8), oh = b[14] | (b[15] << 8);
        if (ow >= 16 && ow <= 1024 && oh >= 16 && oh <= 1024) { *w = ow; *h = oh; }
        if (b[2] == 2 && b[16] == 32) *desc = (uint8_t)((b[17] & 0x20) | 0x08);
    }
    fclose(f);
}
static bool has_img_ext(const char *n) {
    const char *e = strrchr(n, '.'); if (!e) return false;
    return !strcasecmp(e, ".png") || !strcasecmp(e, ".jpg") || !strcasecmp(e, ".jpeg") || !strcasecmp(e, ".tga") || !strcasecmp(e, ".bmp");
}
// Lee solo la cabecera de la imagen para saber su tamano.
static bool peek_dims(const char *path, int *w, int *h) {
    *w = *h = 0; FILE *f = fopen(path, "rb"); if (!f) return false;
    uint8_t b[32]; size_t r = fread(b, 1, sizeof b, f); bool ok = false;
    if (r >= 24 && !memcmp(b, "\x89PNG", 4)) { *w = (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19]; *h = (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23]; ok = true; }
    else if (r >= 26 && b[0] == 'B' && b[1] == 'M') { *w = b[18] | (b[19] << 8) | (b[20] << 16); int hh = b[22] | (b[23] << 8) | (b[24] << 16); *h = hh; ok = true; }
    else if (r >= 2 && b[0] == 0xFF && b[1] == 0xD8) {
        fseek(f, 2, SEEK_SET);
        for (int g = 0; g < 64 && !ok; g++) {
            int c; do { c = fgetc(f); } while (c != EOF && c != 0xFF); if (c == EOF) break;
            int m; do { m = fgetc(f); } while (m == 0xFF); if (m == EOF) break;
            if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) continue;
            int l1 = fgetc(f), l2 = fgetc(f); if (l2 == EOF) break; int len = (l1 << 8) | l2;
            if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) { uint8_t q[5]; if (fread(q, 1, 5, f) == 5) { *h = (q[1] << 8) | q[2]; *w = (q[3] << 8) | q[4]; ok = true; } break; }
            if (len < 2) break; fseek(f, len - 2, SEEK_CUR);
        }
    }
    else if (r >= 18 && strcasestr(path, ".tga")) { *w = b[12] | (b[13] << 8); *h = b[14] | (b[15] << 8); ok = *w > 0 && *h > 0; }
    fclose(f); if (*h < 0) *h = -*h; return ok && *w > 0 && *h > 0;
}
static int cmpIF(const void *a, const void *b) { return strcasecmp(((const IcoFile *)a)->name, ((const IcoFile *)b)->name); }
static void scan_icons(void) {
    nIF = 0; mkdir(ICONDIR, 0777);
    DIR *d = opendir(ICONDIR); if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && nIF < 300) {
        if (e->d_name[0] == '.' || !has_img_ext(e->d_name)) continue;
        IcoFile *f = &IFL[nIF]; memset(f, 0, sizeof *f); snprintf(f->name, sizeof f->name, "%s", e->d_name);
        char p[200]; snprintf(p, sizeof p, "%s/%s", ICONDIR, f->name); peek_dims(p, &f->w, &f->h); nIF++;
    }
    closedir(d); qsort(IFL, nIF, sizeof(IcoFile), cmpIF);
}
static void ic_free_prev(void) { if (ic_tex) SDL_DestroyTexture(ic_tex); ic_tex = NULL; ic_tex_idx = -1; }
static void ic_load_prev(void) {
    ic_free_prev(); ic_tex_idx = isel; if (!nIF || isel >= nIF) return;
    const IcoFile *f = &IFL[isel]; if (f->w <= 0 || f->w > 2048 || f->h > 2048) return;
    char p[200]; snprintf(p, sizeof p, "%s/%s", ICONDIR, f->name);
    SDL_Surface *s = IMG_Load(p); if (s) { ic_tex = SDL_CreateTextureFromSurface(R, s); SDL_FreeSurface(s); }
}
static void icon_open(const Title *t) { uint8_t d; icon_target(t, &ic_dw, &ic_dh, &d); isel = itop = 0; scan_icons(); ic_free_prev(); }
static void reload_title_icon(Title *t) { if (t->tex) SDL_DestroyTexture(t->tex); t->tex = NULL; t->tried = false; }
// Reescala con promedio de area (calidad al reducir) dentro de (dx,dy,dw,dh) de dst; ambos ARGB8888.
static void resample(SDL_Surface *src, SDL_Surface *dst, int dx, int dy, int dw, int dh) {
    const uint32_t *sp = (const uint32_t *)src->pixels; uint32_t *dp = (uint32_t *)dst->pixels; int spp = src->pitch / 4, dpp = dst->pitch / 4;
    for (int y = 0; y < dh; y++) {
        int y0 = (int)((long long)y * src->h / dh), y1 = (int)(((long long)(y + 1) * src->h + dh - 1) / dh); if (y1 <= y0) y1 = y0 + 1; if (y1 > src->h) y1 = src->h;
        for (int x = 0; x < dw; x++) {
            int x0 = (int)((long long)x * src->w / dw), x1 = (int)(((long long)(x + 1) * src->w + dw - 1) / dw); if (x1 <= x0) x1 = x0 + 1; if (x1 > src->w) x1 = src->w;
            uint64_t sa = 0, sr = 0, sg = 0, sb = 0; uint32_t n = 0;
            for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) {
                uint32_t v = sp[yy * spp + xx], a = v >> 24; sa += a; sr += ((v >> 16) & 255) * a; sg += ((v >> 8) & 255) * a; sb += (v & 255) * a; n++;
            }
            uint32_t a = n ? (uint32_t)(sa / n) : 0, r = sa ? (uint32_t)(sr / sa) : 0, g = sa ? (uint32_t)(sg / sa) : 0, b = sa ? (uint32_t)(sb / sa) : 0;
            dp[(dy + y) * dpp + dx + x] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }
}
static int apply_icon(Title *t, const char *file, char *msg, size_t n) {
    int tw_, th_; uint8_t desc; icon_target(t, &tw_, &th_, &desc);
    char dst[200], bak[200]; icon_path(t, dst, sizeof dst, false); icon_path(t, bak, sizeof bak, true);
    bool had = exists(dst);
    SDL_Surface *s = IMG_Load(file);
    if (!s) { snprintf(msg, n, TR("No se pudo leer la imagen.")); return -1; }
    if (s->w > 4096 || s->h > 4096) { SDL_FreeSurface(s); snprintf(msg, n, TR("Imagen demasiado grande (maximo 4096 x 4096).")); return -1; }
    SDL_Surface *c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0); SDL_FreeSurface(s);
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, tw_, th_, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!c || !d) { if (c) SDL_FreeSurface(c); if (d) SDL_FreeSurface(d); snprintf(msg, n, TR("Sin memoria para procesar la imagen.")); return -1; }
    memset(d->pixels, 0, (size_t)d->pitch * d->h);
    int dw = tw_, dh = th_;                                        // se conserva la proporcion y se centra (fondo transparente)
    if ((long long)c->w * th_ > (long long)c->h * tw_) dh = (int)((long long)c->h * tw_ / c->w); else dw = (int)((long long)c->w * th_ / c->h);
    if (dw < 1) dw = 1; if (dh < 1) dh = 1;
    resample(c, d, (tw_ - dw) / 2, (th_ - dh) / 2, dw, dh); SDL_FreeSurface(c);
    if (had && !exists(bak) && !copy_file(dst, bak)) { SDL_FreeSurface(d); snprintf(msg, n, TR("No se pudo guardar la copia del icono original.")); return -1; }
    // Si el icono actual es un TGA de 32 bits sin comprimir del mismo tamano, se escriben SOLO los pixeles dentro del archivo existente:
    // asi conserva su cabecera, propietario y permisos (recrearlo hacia que el menu de la Wii U no pudiera leerlo y mostrara "?").
    g_ilog = NULL;
    long off = 18, osz = file_size(dst); bool inplace = false; uint8_t oh[18];
    if (had) { FILE *q = fopen(dst, "rb"); if (q) { if (fread(oh, 1, 18, q) == 18 && oh[2] == 2 && oh[16] == 32 && (oh[12] | (oh[13] << 8)) == tw_ && (oh[14] | (oh[15] << 8)) == th_) { off = 18 + oh[0]; inplace = osz >= off + (long)tw_ * th_ * 4; } fclose(q); } }
    ilog("icono %s  %dx%d  en sitio=%d  tam original=%ld\n", dst, tw_, th_, (int)inplace, osz);
    FILE *f = fopen(dst, inplace ? "r+b" : "wb"); bool ok = f != NULL;
    if (ok) {
        uint8_t hd[18] = {0}; hd[2] = 2; hd[12] = tw_ & 255; hd[13] = tw_ >> 8; hd[14] = th_ & 255; hd[15] = th_ >> 8; hd[16] = 32; hd[17] = desc;
        if (inplace) ok = fseek(f, off, SEEK_SET) == 0; else ok = fwrite(hd, 1, 18, f) == 18;
        uint8_t *row = (uint8_t *)malloc((size_t)tw_ * 4); const uint32_t *px = (const uint32_t *)d->pixels; int pp = d->pitch / 4;
        for (int y = 0; ok && row && y < th_; y++) {
            const uint32_t *sr = px + ((desc & 0x20) ? y : th_ - 1 - y) * pp;
            for (int x = 0; x < tw_; x++) { uint32_t v = sr[x]; row[x * 4] = v & 255; row[x * 4 + 1] = (v >> 8) & 255; row[x * 4 + 2] = (v >> 16) & 255; row[x * 4 + 3] = v >> 24; }
            ok = fwrite(row, 1, (size_t)tw_ * 4, f) == (size_t)tw_ * 4;
        }
        if (!row) ok = false; free(row);
        if (fclose(f) != 0) ok = false;
    }
    SDL_FreeSurface(d);
    long nsz = file_size(dst); if (ok && (inplace ? nsz != osz : nsz != 18 + (long)tw_ * th_ * 4)) ok = false;
    ilog("escritura %s  tam final=%ld\n", ok ? "OK" : "FALLO", nsz);
    if (!ok) {
        if (exists(bak)) copy_file(bak, dst); else if (!had) remove(dst);
        fix_perm_flush(dst); if (g_ilog) { fclose(g_ilog); g_ilog = NULL; }
        snprintf(msg, n, TR("No se pudo escribir el icono (se dejo el original).")); return -1;
    }
    fix_perm_flush(dst); if (exists(bak)) fix_perm_flush(bak);
    if (g_ilog) { fclose(g_ilog); g_ilog = NULL; }
    reload_title_icon(t);
    snprintf(msg, n, TR("Icono cambiado (%d x %d). Si el menu de la Wii U no lo muestra, reinicia la consola."), tw_, th_);
    return 0;
}
static int restore_icon(Title *t, char *msg, size_t n) {
    char dst[200], bak[200]; icon_path(t, dst, sizeof dst, false); icon_path(t, bak, sizeof bak, true);
    if (!exists(bak)) { snprintf(msg, n, TR("Este juego no tiene copia del icono original.")); return -1; }
    if (!copy_file(bak, dst)) { snprintf(msg, n, TR("No se pudo restaurar el icono.")); return -1; }
    g_ilog = NULL; fix_perm_flush(dst); if (g_ilog) { fclose(g_ilog); g_ilog = NULL; }
    remove(bak); reload_title_icon(t); snprintf(msg, n, TR("Icono original restaurado.")); return 0;
}

// ---------- desinstalar ----------
static int mcp_uninstall(int h, const char *path, const char *mnt_path) {
    MCPInstallTitleInfo out __attribute__((aligned(0x40))); memset(&out, 0, sizeof out);
    int r = MCP_UninstallTitleAsync(h, path, &out);
    if (r < 0) return r;
    for (int i = 0; i < 300 && exists(mnt_path); i++) SDL_Delay(200);   // espera hasta 60 s (esto corre en un hilo aparte)
    return 0;
}
static int do_uninstall(const Title *t, bool delsave, char *msg, size_t n) {
    int h = MCP_Open(); if (h < 0) { snprintf(msg, n, TR("No se pudo abrir MCP (%d)"), h); return -1; }
    const char *dv = t->usb ? "storage_usb01" : "storage_mlc01", *mn = t->usb ? "usb" : "mlc"; char p[200], m[200]; int r = 0;
    if (t->dlc) { ustat(TR("Quitando el DLC...")); snprintf(p, sizeof p, "/vol/%s/usr/title/0005000c/%08x", dv, t->lo); snprintf(m, sizeof m, "%s:/usr/title/0005000c/%08x", mn, t->lo); mcp_uninstall(h, p, m); }
    if (t->upd) { ustat(TR("Quitando la actualizacion...")); snprintf(p, sizeof p, "/vol/%s/usr/title/0005000e/%08x", dv, t->lo); snprintf(m, sizeof m, "%s:/usr/title/0005000e/%08x", mn, t->lo); mcp_uninstall(h, p, m); }
    ustat(TR("Quitando el juego...")); snprintf(p, sizeof p, "/vol/%s/usr/title/00050000/%08x", dv, t->lo); snprintf(m, sizeof m, "%s:/usr/title/00050000/%08x", mn, t->lo);
    r = mcp_uninstall(h, p, m); MCP_Close(h);
    if (r < 0) { snprintf(msg, n, TR("Error al desinstalar (codigo %d)"), r); return r; }
    if (delsave) {
        ustat(TR("Buscando y borrando las partidas...")); int found = 0, left = delete_saves(t->lo, &found);
        if (left) snprintf(msg, n, TR("Juego desinstalado, pero %d carpeta(s) de partidas no se pudieron borrar."), left);
        else if (!found) snprintf(msg, n, TR("Juego desinstalado. No se encontraron partidas (se busco en memoria interna, disco WFS y SD)."));
        else snprintf(msg, n, TR("Juego desinstalado y partidas borradas (%d carpeta%s)."), found, found == 1 ? "" : "s");
        return 0;
    }
    snprintf(msg, n, TR("Juego desinstalado. Partidas conservadas."));
    return 0;
}

// ---------- instalar WUP ----------
typedef struct { char name[96]; bool valid; } Wup;
static Wup WP[200]; static int nW;
static bool wup_has_apps(const char *dir) {
    DIR *d = opendir(dir); if (!d) return false; struct dirent *e; bool ok = false;
    while ((e = readdir(d))) { size_t l = strlen(e->d_name); if (l > 4 && !strcasecmp(e->d_name + l - 4, ".app")) { ok = true; break; } }
    closedir(d); return ok;
}
static void scan_wup(void) {
    nW = 0; DIR *d = opendir("sd:/install"); if (!d) return; struct dirent *e;
    while ((e = readdir(d)) && nW < 200) {
        if (e->d_name[0] == '.') continue;
        char p[300]; snprintf(p, sizeof p, "sd:/install/%s", e->d_name); struct stat st;
        if (stat(p, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
        snprintf(WP[nW].name, sizeof WP[nW].name, "%s", e->d_name);
        char a[320], b[320];
        snprintf(a, sizeof a, "%s/title.tmd", p); snprintf(b, sizeof b, "%s/title.tik", p);
        WP[nW].valid = exists(a) && exists(b) && wup_has_apps(p); nW++;
    }
    closedir(d);
}
static void draw_progress(const char *name, const char *target, uint64_t done, uint64_t total, const char *state, uint32_t t0) {
    background(TR("Instalando WUP"), name);
    card(140, 150, 1000, 340, 26, C_CARDBG);
    char b[160], f[32], t[32];
    txt(F_S, state, 190, 180, C_ACC, 0);
    snprintf(b, sizeof b, TR("Destino: %s"), target); txt(F_S, b, 1090, 180, C_DIM, 2);
    double frac = total ? (double)done / (double)total : 0; if (frac > 1) frac = 1;
    snprintf(b, sizeof b, "%.0f%%", frac * 100.0); txt(F_XL, b, W / 2, 215, C_TXT, 1);
    bar(190, 300, 900, 44, frac, C_ACC, C_ACC2, true);
    fmt_size(done, f, sizeof f); fmt_size(total, t, sizeof t);
    snprintf(b, sizeof b, TR("%s de %s"), f, t); txt(F_M, b, 190, 372, C_TXT, 0);
    double el = (SDL_GetTicks() - t0) / 1000.0;
    if (el > 2.0 && done > 0) {
        double sp = done / el; int eta = total > done ? (int)((total - done) / sp) : 0;
        snprintf(b, sizeof b, "%.1f MB/s", sp / 1048576.0); txt(F_M, b, 1090, 372, C_TXT, 2);
        snprintf(b, sizeof b, TR("Tiempo restante: %d:%02d"), eta / 60, eta % 60); txt(F_S, b, 1090, 420, C_DIM, 2);
    } else txt(F_S, TR("Calculando velocidad..."), 1090, 420, C_DIM, 2);
    snprintf(b, sizeof b, TR("Tiempo transcurrido: %d:%02d"), (int)el / 60, (int)el % 60); txt(F_S, b, 190, 420, C_DIM, 0);
    footer_bar(NULL, 0, TR("No apagues la consola ni quites la SD durante la instalacion"));
    SDL_RenderPresent(R);
}
// Traduce los codigos de error MCP mas comunes (los mismos que muestran WUP Installer / Transfer Tools).
static const char *mcp_err_txt(int r) {
    switch ((uint32_t)r) {
    case 0xFFFBF3E2: return TR("Faltan archivos en la carpeta (title.tmd/.tik/.app) o la ruta no es legible");
    case 0xFFFBF440: return TR("WUP incompleto o con firma no valida (DLC/eShop requieren sigpatches)");
    case 0xFFFBF442: return TR("Titulo no valido o ya instalado con otra version");
    case 0xFFFCFFE9: return TR("No se puede acceder al USB (esta conectado y formateado por la Wii U?)");
    case 0xFFFBFC17: return TR("No se pudo leer la carpeta desde la SD");
    default: return "";
    }
}
static void fail_msg(char *msg, size_t n, const char *what, int r) {
    const char *t = mcp_err_txt(r);
    snprintf(msg, n, "%s (0x%08X)%s%s", what, (unsigned)r, *t ? ": " : "", t);
}
// Instalacion MCP generica. paths: rutas candidatas tal como las ve IOSU (se usa la primera que MCP_InstallGetInfo acepte).
static int mcp_install_core(const char *title, const char **paths, int np, bool to_usb, const char *state, char *msg, size_t n) {
    int h = MCP_Open(); if (h < 0) { fail_msg(msg, n, TR("No se pudo abrir MCP"), h); return -1; }
    const char *path = paths[0]; int r = -1;
    MCPInstallInfo info __attribute__((aligned(0x40)));
    for (int i = 0; i < np; i++) {
        memset(&info, 0, sizeof info);
        r = MCP_InstallGetInfo(h, paths[i], &info);
        if (r >= 0) { path = paths[i]; break; }
    }
    if (r < 0) { fail_msg(msg, n, TR("WUP no valido o ilegible"), r); MCP_Close(h); return r; }
    r = MCP_InstallSetTargetDevice(h, to_usb ? MCP_INSTALL_TARGET_USB : MCP_INSTALL_TARGET_MLC);
    if (r < 0) { fail_msg(msg, n, TR("No se pudo fijar el destino"), r); MCP_Close(h); return r; }
    r = MCP_InstallSetTargetUsb(h, to_usb ? 1 : 0);
    if (r < 0) { fail_msg(msg, n, TR("No se pudo fijar el USB de destino"), r); MCP_Close(h); return r; }
    MCPInstallTitleInfo tinfo __attribute__((aligned(0x40))); memset(&tinfo, 0, sizeof tinfo);
    r = MCP_InstallTitleAsync(h, path, &tinfo);
    if (r < 0) { fail_msg(msg, n, TR("No se pudo iniciar la instalacion"), r); MCP_Close(h); return r; }
    const char *tg = to_usb ? TR("Disco duro (WFS)") : TR("Memoria interna (MLC)");
    uint32_t start = SDL_GetTicks(), idle = 0; bool seen = false; int err = 0; MCPInstallProgress pr __attribute__((aligned(0x40)));
    for (;;) {
        SDL_Event ev; while (SDL_PollEvent(&ev)) {}
        memset(&pr, 0, sizeof pr);
        int q = MCP_InstallGetProgress(h, &pr);
        if (q < 0) { err = q; break; }                         // MCP informa aqui del fallo de la instalacion
        if (pr.inProgress) { seen = true; idle = 0; }
        else if (SDL_GetTicks() - start > 3000 && (seen || ++idle > 60)) break;
        draw_progress(title, tg, pr.sizeProgress, pr.sizeTotal, state, start);
        SDL_Delay(100);
    }
    MCP_Close(h);
    if (err) { fail_msg(msg, n, TR("La instalacion fallo"), err); return err; }
    snprintf(msg, n, TR("Instalacion terminada. Reinicia la consola si el juego no aparece."));
    return 0;
}
// Desde sd:/install. MCP corre dentro de IOSU y NO ve la ruta /vol/external01 que usa el PPC: la SD, para MCP,
// se llama /vol/app_sd (es lo que usan WUP Installer GX2, Y Mod y NUSspli).
static int run_install(const char *folder, bool to_usb, char *msg, size_t n) {
    char p0[320], p1[320];
    snprintf(p0, sizeof p0, "/vol/app_sd/install/%s", folder); snprintf(p1, sizeof p1, "/vol/external01/install/%s", folder);
    const char *paths[2] = {p0, p1};
    return mcp_install_core(folder, paths, 2, to_usb, TR("Copiando contenido..."), msg, n);
}

// ---------- volumenes del sistema (lo que FTPiiU muestra como /fs/vol/...) ----------
typedef struct { char name[40], dev[20], label[44], mount[40]; int media; } VolInfo;
static VolInfo g_vols[28]; static int g_nvols, g_vol_err;
static void scan_volumes(void) {
    g_nvols = 0; g_vol_err = 0; if (!g_fsa) { g_vol_err = -1; return; }
    FSADirectoryHandle h = 0; FSError e = FSAOpenDir(g_fsa, "/vol", &h);
    if (e != FS_ERROR_OK) { g_vol_err = (int)e; return; }
    FSADirectoryEntry de;
    while (g_nvols < 28 && FSAReadDir(g_fsa, h, &de) == FS_ERROR_OK) {
        if (de.name[0] == '.' || !de.name[0]) continue;
        VolInfo *v = &g_vols[g_nvols]; memset(v, 0, sizeof *v); snprintf(v->name, sizeof v->name, "%s", de.name);
        char path[300]; snprintf(path, sizeof path, "/vol/%s", de.name);
        FSAVolumeInfo vi; memset(&vi, 0, sizeof vi);
        if (FSAGetVolumeInfo(g_fsa, path, &vi) == FS_ERROR_OK) {
            snprintf(v->dev, sizeof v->dev, "%.15s", vi.devicePath); snprintf(v->label, sizeof v->label, "%.40s", vi.volumeLabel);
            snprintf(v->mount, sizeof v->mount, "%.36s", vi.mountPath); v->media = (int)vi.mediaState;
        } else strcpy(v->dev, "-");
        g_nvols++;
    }
    FSACloseDir(g_fsa, h);
}

// ---------- instalar desde un USB exFAT (el sistema no lo monta: se lee por raw) ----------
// Igual que Wii U Transfer Tools: se copia el WUP a usr/tmp del disco de destino y desde ahi lo instala MCP; luego se borra.
static Raw g_xraw; static XVol g_xv; static bool g_xok; static XPkg g_xp[64]; static int g_nxp; static char g_xdev[16];
static void usb_close(void) {
    for (int i = 0; i < g_nxp; i++) xpkg_free(&g_xp[i]);
    g_nxp = 0; if (g_xok) xvol_free(&g_xv);
    if (g_xraw.open) raw_close(&g_xraw);
    g_xok = false;
}
static int cmp_pkg(const void *a, const void *b) { return strcasecmp(((const XPkg *)a)->name, ((const XPkg *)b)->name); }
// ---- Sondeo de dispositivos raw ----
// Con SD emulada (5upartsd) el disco ocupa el primer USB y la SD, asi que el segundo USB (el pendrive) puede aparecer con
// otro nombre u otro numero. Por eso NO se fija una lista corta: se prueban muchos nombres (usb/ums/ext/sdcard), se lista
// /dev si el sistema lo permite y se anaden los dispositivos de /vol. Los que fallan se agrupan por codigo de error.
#define MAXCAND 96
#define MAXPROBE 14
static char g_cand[MAXCAND][32]; static int g_ncand;
static char g_probe[MAXPROBE][256]; static int g_nprobe, g_probe_sel = -1; static uint32_t g_last_usb_scan;
static char g_log[8192]; static size_t g_logn;
static void lg(const char *fmt, ...) {
    if (g_logn >= sizeof g_log - 1) return;
    va_list ap; va_start(ap, fmt); int n = vsnprintf(g_log + g_logn, sizeof g_log - g_logn, fmt, ap); va_end(ap);
    if (n > 0) g_logn += ((size_t)n < sizeof g_log - g_logn) ? (size_t)n : sizeof g_log - g_logn - 1;
}
static bool dev_blocked(const char *name) {                          // nunca se abren: memoria interna, disco optico, etc.
    static const char *bad[] = {"mlc", "slc", "odd", "ramdisk"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; i++) if (!strncasecmp(name, bad[i], strlen(bad[i]))) return true;
    return false;
}
static void cand_add(const char *dev) {
    if (g_ncand >= MAXCAND || strncmp(dev, "/dev/", 5) || strlen(dev) >= sizeof g_cand[0] || dev_blocked(dev + 5)) return;
    for (int i = 0; i < g_ncand; i++) if (!strcmp(g_cand[i], dev)) return;
    strcpy(g_cand[g_ncand++], dev);
}
static void cand_pattern(const char *pfx, int from, int to) {
    for (int i = from; i <= to; i++) { char d[32]; snprintf(d, sizeof d, "/dev/%s%02d", pfx, i); cand_add(d); }
}
static void cand_from_dev_dir(void) {                                // si FSA deja listar /dev, se prueba todo lo que aparezca
    FSADirectoryHandle h = 0; if (FSAOpenDir(g_fsa, "/dev", &h) != FS_ERROR_OK) { lg(TR("/dev: no se puede listar\n")); return; }
    FSADirectoryEntry de; lg("/dev:");
    while (g_ncand < MAXCAND && FSAReadDir(g_fsa, h, &de) == FS_ERROR_OK) {
        if (de.name[0] == '.' || !de.name[0]) continue;
        char d[48]; snprintf(d, sizeof d, "/dev/%.30s", de.name); lg(" %s", de.name); cand_add(d);
    }
    lg("\n"); FSACloseDir(g_fsa, h);
}
static void probe_line(const char *s) { if (g_nprobe < MAXPROBE) snprintf(g_probe[g_nprobe++], sizeof g_probe[0], "%s", s); }
static void usb_scan(bool save_log) {
    usb_close(); g_nprobe = 0; g_probe_sel = -1; g_logn = 0; g_log[0] = 0; g_last_usb_scan = SDL_GetTicks();
    if (!g_fsa) { probe_line(TR("Sin cliente FSA (Mocha no disponible)")); return; }
    scan_volumes();
    g_ncand = 0;
    cand_pattern("usb", 1, 16); cand_pattern("ums", 1, 8); cand_pattern("ext", 1, 4); cand_pattern("sdcard", 1, 2);
    cand_from_dev_dir();
    lg(TR("Volumenes (/vol): %d (error al listar: %d)\n"), g_nvols, g_vol_err);
    for (int i = 0; i < g_nvols; i++) { lg("  %s -> %s [%s] %s\n", g_vols[i].name, g_vols[i].dev, g_vols[i].label, g_vols[i].mount); cand_add(g_vols[i].dev); }
    lg(TR("Candidatos: %d\n"), g_ncand);
    int ferr[MAXCAND], nf = 0; const char *fname[MAXCAND];
    for (int i = 0; i < g_ncand; i++) {
        const char *nm = g_cand[i] + 5; Raw tmp;
        if (!raw_open(&tmp, g_fsa, g_cand[i])) { ferr[nf] = tmp.err; fname[nf++] = nm; lg(TR("  %s: no abre (error %d)\n"), nm, tmp.err); continue; }
        char d[130]; raw_describe(&tmp, d, sizeof d);
        char inf[80];                                               // capacidad y sector que declara la consola (0 sectores = sin medio)
        { FSADeviceInfo di; memset(&di, 0, sizeof di); FSError ie = FSAGetDeviceInfo(g_fsa, g_cand[i], &di);
          if (ie == FS_ERROR_OK && di.deviceSizeInSectors == 0) snprintf(inf, sizeof inf, TR("0 sect: NEUTRALIZADO por 5upartsd"));
          else if (ie == FS_ERROR_OK) snprintf(inf, sizeof inf, "%llu sect x %u B = %.2f GB", (unsigned long long)di.deviceSizeInSectors, (unsigned)di.deviceSectorSize, (double)di.deviceSizeInSectors * (double)di.deviceSectorSize / 1073741824.0);
          else snprintf(inf, sizeof inf, "info: error %d", (int)ie); }
        bool isx = false;
        if (!(g_xok && g_nxp > 0)) { XVol tv; if (xvol_find(&tv, &tmp)) { isx = true; xvol_free(&tv); } }   // ya hay un origen con WUP: solo se describe
        raw_close(&tmp);
        bool chosen = false;
        if (isx) {                                                   // este exFAT pasa a ser el origen (sustituye a uno anterior sin WUP)
            usb_close(); g_probe_sel = -1;
            if (raw_open(&g_xraw, g_fsa, g_cand[i])) {
                if (xvol_find(&g_xv, &g_xraw)) {
                    g_xok = true; chosen = true; snprintf(g_xdev, sizeof g_xdev, "%s", nm);
                    g_nxp = xscan(&g_xv, g_xp, 64); qsort(g_xp, g_nxp, sizeof(XPkg), cmp_pkg);
                } else raw_close(&g_xraw);
            }
        }
        char ln[256]; snprintf(ln, sizeof ln, "%s [%s]: %s", nm, inf, d);
        if (g_nprobe < MAXPROBE) { if (chosen) g_probe_sel = g_nprobe; probe_line(ln); }
        lg("  %s%s\n", ln, chosen ? TR("   <- ORIGEN") : "");
    }
    bool used[MAXCAND]; memset(used, 0, sizeof used);               // dispositivos que no abren, agrupados por codigo de error
    for (int i = 0, lines = 0; i < nf && lines < 3; i++) {
        if (used[i]) continue;
        char l[176]; size_t o = (size_t)snprintf(l, sizeof l, TR("Sin acceso, error %d (0x%08X): "), ferr[i], (unsigned)ferr[i]); int cnt = 0;
        if (o >= sizeof l) o = sizeof l - 1;
        for (int j = i; j < nf; j++) if (ferr[j] == ferr[i] && !used[j]) {
            used[j] = true; cnt++;
            if (cnt <= 8 && o + 12 < sizeof l) o += (size_t)snprintf(l + o, sizeof l - o, "%s ", fname[j]);
        }
        if (cnt > 8 && o + 24 < sizeof l) snprintf(l + o, sizeof l - o, "... (%d)", cnt);
        probe_line(l); lines++;
    }
    if (g_xok) lg(TR("Origen exFAT: %s, %d paquetes WUP\n"), g_xdev, g_nxp); else lg(TR("No se encontro ningun exFAT\n"));
    (void)save_log;                                  // el registro solo se queda en memoria (pantalla Diagnostico)
    g_last_usb_scan = SDL_GetTicks();
}
static bool user_cancel(void) { return (read_hold() & K_B) != 0; }
static void mkdirs_for(const char *base, const char *rel) {          // crea las subcarpetas de rel dentro de base
    char t[400]; snprintf(t, sizeof t, "%s/%s", base, rel);
    for (char *q = t + strlen(base) + 1; *q; q++) if (*q == '/') { *q = 0; mkdir(t, 0777); *q = '/'; }
}
// ---------- copia USB exFAT -> disco con lectura y escritura en paralelo ----------
typedef struct { uint8_t *buf; uint32_t len; int file; bool last; } PSlot;      // last = ultimo bloque del archivo
typedef struct {
    XPkg *p; const char *stage; PSlot slot[8]; int nslot; uint32_t slot_sz;
    SDL_sem *free_s, *full_s; volatile int stop, err, rdone, wdone; volatile uint32_t done_k;   // done_k: KiB ya escritos
} Pipe;
static int pipe_reader(void *arg) {
    Pipe *P = (Pipe *)arg; int w = 0;
    for (int i = 0; i < P->p->nf && !P->stop; i++) {
        XFile *f = &P->p->f[i]; XStream s; xs_open(&s, &g_xv, f->first, f->contig, f->size);
        do {
            while (SDL_SemWaitTimeout(P->free_s, 50) != 0) if (P->stop) goto out;
            PSlot *sl = &P->slot[w];
            uint64_t rem = s.size - s.pos; uint32_t want = rem < P->slot_sz ? (uint32_t)rem : P->slot_sz;
            int64_t got = want ? xs_read(&s, sl->buf, want) : 0;
            if (got != (int64_t)want) { P->err = 1; P->stop = 1; goto out; }
            sl->len = want; sl->file = i; sl->last = (s.pos >= s.size);
            SDL_SemPost(P->full_s); w = (w + 1) % P->nslot;
        } while (s.pos < s.size);
    }
out:
    P->rdone = 1; return 0;
}
static int pipe_writer(void *arg) {
    Pipe *P = (Pipe *)arg; int r = 0, cur = -1; FILE *o = NULL; uint64_t bytes = 0;
    while (!P->stop) {
        if (SDL_SemWaitTimeout(P->full_s, 50) != 0) { if (P->rdone && SDL_SemValue(P->full_s) == 0) break; continue; }
        PSlot *sl = &P->slot[r];
        if (sl->file != cur) {
            if (o) { fclose(o); o = NULL; }
            cur = sl->file; char dst[400]; snprintf(dst, sizeof dst, "%s/%s", P->stage, P->p->f[cur].rel);
            mkdirs_for(P->stage, P->p->f[cur].rel);
            o = fopen(dst, "wb"); if (!o) { P->err = 2; P->stop = 1; break; }
        }
        if (sl->len && fwrite(sl->buf, 1, sl->len, o) != sl->len) { P->err = 2; P->stop = 1; break; }
        bytes += sl->len; P->done_k = (uint32_t)(bytes >> 10);
        if (sl->last) { int cr = fclose(o); o = NULL; cur = -1; if (cr != 0) { P->err = 2; P->stop = 1; break; } }
        SDL_SemPost(P->free_s); r = (r + 1) % P->nslot;
    }
    if (o) fclose(o);
    P->wdone = 1; return 0;
}
// Devuelve 0 = bien, 1 = error de lectura, 2 = error de escritura, 3 = cancelado, 4 = sin memoria / sin hilos.
static int pipe_copy(XPkg *p, const char *stage, const char *target, uint32_t t0) {
    Pipe *P = (Pipe *)calloc(1, sizeof *P); if (!P) return 4;
    P->p = p; P->stage = stage;
    static const struct { int n; uint32_t sz; } plan[3] = {{6, 2u << 20}, {4, 1u << 20}, {3, 512u << 10}};   // bloques x tamano
    for (int k = 0; k < 3 && !P->nslot; k++) {
        int ok = 0;
        for (; ok < plan[k].n; ok++) { P->slot[ok].buf = (uint8_t *)memalign(0x40, plan[k].sz); if (!P->slot[ok].buf) break; }
        if (ok == plan[k].n) { P->nslot = ok; P->slot_sz = plan[k].sz; }
        else for (int j = 0; j < ok; j++) { free(P->slot[j].buf); P->slot[j].buf = NULL; }
    }
    int err = 0; SDL_Thread *tr = NULL, *tw = NULL;
    if (P->nslot) { P->free_s = SDL_CreateSemaphore((Uint32)P->nslot); P->full_s = SDL_CreateSemaphore(0); }
    if (!P->nslot || !P->free_s || !P->full_s) err = 4;
    else {
        tr = SDL_CreateThread(pipe_reader, "cp_leer", P); tw = SDL_CreateThread(pipe_writer, "cp_escribir", P);
        if (!tr || !tw) { P->stop = 1; err = 4; }
    }
    uint32_t last = 0;
    while (!err && !P->wdone) {
        SDL_Event ev; while (SDL_PollEvent(&ev)) {}
        uint32_t now = SDL_GetTicks();
        if (now - last > 100) { last = now; draw_progress(p->name, target, (uint64_t)P->done_k << 10, p->total, TR("Copiando desde el USB al disco duro (1/2)..."), t0); }
        if (user_cancel() && !P->err) { P->err = 3; P->stop = 1; }
        SDL_Delay(10);
    }
    if (err) P->stop = 1;
    if (tr) SDL_WaitThread(tr, NULL);
    if (tw) SDL_WaitThread(tw, NULL);
    if (!err) err = P->err;
    if (P->free_s) SDL_DestroySemaphore(P->free_s);
    if (P->full_s) SDL_DestroySemaphore(P->full_s);
    for (int j = 0; j < 8; j++) free(P->slot[j].buf);
    free(P);
    return err;
}
static int run_install_usb(XPkg *p, bool to_usb, char *msg, size_t n) {
    const char *mnt = to_usb ? "usb" : "mlc", *vol = to_usb ? "/vol/storage_usb01" : "/vol/storage_mlc01";
    char f1[32], f2[32];
    // 1) espacio: se necesita la copia temporal MAS la instalacion
    uint64_t fr = 0;
    if (g_fsa && FSAGetFreeSpaceSize(g_fsa, vol, &fr) == FS_ERROR_OK) {
        uint64_t need = p->total * 2 + (128ULL << 20);
        if (fr < need) {
            fmt_size(need, f1, sizeof f1); fmt_size(fr, f2, sizeof f2);
            snprintf(msg, n, TR("Espacio insuficiente en %s: hacen falta %s (copia temporal + instalacion) y hay %s libres."), to_usb ? TR("el disco duro") : TR("la memoria interna"), f1, f2);
            return -1;
        }
    }
    // 2) carpeta temporal
    char clean[40]; size_t ci = 0;
    for (const char *q = p->name; *q && ci < sizeof clean - 1; q++) clean[ci++] = (isalnum((unsigned char)*q) || *q == '-' || *q == '_') ? *q : '_';
    clean[ci] = 0;
    char stage[160], mcp[200], t[80];
    snprintf(stage, sizeof stage, "%s:/usr/tmp/Utools_%s", mnt, clean); snprintf(mcp, sizeof mcp, "%s/usr/tmp/Utools_%s", vol, clean);
    snprintf(t, sizeof t, "%s:/usr", mnt); mkdir(t, 0777); snprintf(t, sizeof t, "%s:/usr/tmp", mnt); mkdir(t, 0777);
    rm_rf(stage);
    if (mkdir(stage, 0777) != 0 && !exists(stage)) { snprintf(msg, n, TR("No se pudo crear la carpeta temporal en %s:/usr/tmp"), mnt); return -1; }
    // 3) copiar desde el USB exFAT: un hilo LEE del USB y otro ESCRIBE en el disco a la vez (cola de bloques grandes),
    //    asi la lectura y la escritura se solapan en vez de esperarse. La pantalla se dibuja en este hilo sin frenar la copia.
    char tgs[40]; snprintf(tgs, sizeof tgs, "%s", to_usb ? TR("Disco duro (WFS)") : TR("Memoria interna (MLC)"));
    uint32_t t0 = SDL_GetTicks(); int err = pipe_copy(p, stage, tgs, t0);      // err: 1 lectura, 2 escritura, 3 cancelado, 4 sin memoria/hilos
    if (err) {
        busy(TR("Limpiando archivos temporales...")); rm_rf(stage);
        if (err == 1) snprintf(msg, n, TR("Error leyendo el USB exFAT (se desconecto o hay sectores danados)."));
        else if (err == 2) snprintf(msg, n, TR("Error escribiendo en %s: el disco puede estar lleno."), to_usb ? TR("el disco duro") : TR("la memoria interna"));
        else if (err == 4) snprintf(msg, n, TR("Sin memoria para copiar."));
        else snprintf(msg, n, TR("Instalacion cancelada. Se borraron los archivos temporales."));
        return -1;
    }
    // 4) instalar con MCP desde la carpeta temporal y limpiar
    const char *paths[1] = {mcp};
    int r = mcp_install_core(p->name, paths, 1, to_usb, TR("Instalando en el sistema (2/2)..."), msg, n);
    busy(TR("Limpiando archivos temporales...")); rm_rf(stage);
    return r;
}
// ---------- exportar partidas ----------
// Estructura (como las ranuras de SaveMii), dentro de la carpeta de la app:
//   Save/<juego>/Copia N/80000001/ ...   una carpeta por usuario (id de cuenta)
//                           common/          datos compartidos por todos los usuarios
// El contenido de "Copia N" es el de usr/save/00050000/<id>/user. Nunca se sobrescribe una copia.
#define SAVEDIR APPDIR "/Save"
#define OLDSAVEDIR APPDIR "/Partidas"   // nombre de versiones anteriores
#define WIPEFLAG APPDIR "/limpieza_copias.flag"
// UNA sola vez (la marca se guarda en la SD): borra las copias exportadas por versiones anteriores ("Partidas" y "Save").
// Despues las copias nuevas se conservan normalmente.
static void wipe_old_exports(void) {
    if (!sys.sd || exists(WIPEFLAG)) return;
    busy(TR("Limpiando copias antiguas..."));
    rm_rf(OLDSAVEDIR); rm_rf(SAVEDIR);
    mkdir(APPDIR, 0777); FILE *f = fopen(WIPEFLAG, "w"); if (f) { fputs("done\n", f); fclose(f); }
}
#define IDFILE "utools_id.txt"          // en la carpeta del juego: a que juego pertenece
#define INFOFILE "utools_copia.txt"     // en cada copia: fecha y que contiene
#define MAXACC 12
#define EVIS 5
typedef struct { int t; bool mlc, common, marked; int na, copies; uint64_t size; char acc[MAXACC][12]; } Exp;   // t: indice en T[]
static Exp EX[MAXT]; static int nSV, svsel, svtop;
typedef struct { char id[12]; char name[40]; } Acct;
static Acct ACC[MAXACC]; static int nACC, whosel, whotop;       // usuarios presentes en los juegos marcados
static bool who_common;
typedef struct { uint8_t *buf; uint64_t done, total; uint32_t files, t0, last; int err; const char *name; int idx, count; bool import, nocancel; } Cp;   // err: 1 lectura, 2 escritura, 3 cancelado

static void save_path(const char *mnt, uint32_t lo, char *o, size_t n) { snprintf(o, n, "%s:/usr/save/00050000/%08x", mnt, lo); }
static bool is_account(const char *n) { return strlen(n) == 8 && !strncmp(n, "80", 2); }
static int cmp_id(const void *a, const void *b) { return strcasecmp((const char *)a, (const char *)b); }
static int list_accounts(const char *dir, char out[][12], int max) {
    DIR *d = opendir(dir); if (!d) return 0; struct dirent *e; int n = 0;
    while ((e = readdir(d)) && n < max) if (is_account(e->d_name)) snprintf(out[n++], 12, "%.8s", e->d_name);
    closedir(d); qsort(out, n, 12, cmp_id); return n;
}
// Nombre del Mii de una cuenta: linea "MiiName=" (UTF-16 en hexadecimal) de su account.dat. Si no se puede leer, queda el id.
static void account_name(const char *id, char *out, size_t n) {
    snprintf(out, n, g_lang == LANG_EN ? "User %s" : "Usuario %s", id);
    char p[120]; snprintf(p, sizeof p, "mlc:/usr/save/system/act/%s/account.dat", id);
    FILE *f = fopen(p, "r"); if (!f) return; char ln[256];
    while (fgets(ln, sizeof ln, f)) {
        if (strncmp(ln, "MiiName=", 8)) continue;
        char nm[40]; size_t j = 0;
        for (const char *q = ln + 8; isxdigit((unsigned char)q[0]) && isxdigit((unsigned char)q[1]) && isxdigit((unsigned char)q[2]) && isxdigit((unsigned char)q[3]) && j + 4 < sizeof nm; q += 4) {
            char h[5] = {q[0], q[1], q[2], q[3], 0}; unsigned c = (unsigned)strtoul(h, NULL, 16); if (!c) break;
            if (c < 0x80) nm[j++] = (char)c;
            else if (c < 0x800) { nm[j++] = (char)(0xC0 | (c >> 6)); nm[j++] = (char)(0x80 | (c & 63)); }
            else { nm[j++] = (char)(0xE0 | (c >> 12)); nm[j++] = (char)(0x80 | ((c >> 6) & 63)); nm[j++] = (char)(0x80 | (c & 63)); }
        }
        nm[j] = 0; if (j) snprintf(out, n, "%s", nm);
        break;
    }
    fclose(f);
}
// Nombre de carpeta valido en FAT32. ascii = true: solo caracteres basicos (por si la SD rechaza simbolos raros).
static void folder_name(const char *name, uint32_t lo, bool ascii, char *o, size_t n) {
    size_t j = 0;
    for (const unsigned char *q = (const unsigned char *)name; *q && j + 4 < n;) {
        int len = *q < 0x80 ? 1 : (*q >= 0xF0 ? 4 : (*q >= 0xE0 ? 3 : 2));
        if (len == 1) { if (*q >= 32 && *q != 127 && !strchr("\\/:*?\"<>|", *q)) o[j++] = (char)*q; q++; continue; }
        bool full = true; for (int k = 1; k < len; k++) if ((q[k] & 0xC0) != 0x80) full = false;
        if (!full) { q++; continue; }
        if (!ascii && j + len < n) { memcpy(o + j, q, len); j += len; }
        q += len;
    }
    while (j && (o[j - 1] == ' ' || o[j - 1] == '.')) j--;
    o[j] = 0;
    if (!j || o[0] == '.') snprintf(o, n, "%08X", lo);
}
static bool read_id(const char *dir, uint32_t *lo) {
    char p[420]; snprintf(p, sizeof p, "%s/%s", dir, IDFILE); FILE *f = fopen(p, "r"); if (!f) return false;
    unsigned v = 0; bool ok = fscanf(f, "%x", &v) == 1; fclose(f); *lo = v; return ok;
}
// Nombre del juego en ingles (longname_en de su meta.xml) para nombrar las carpetas de las copias, sea cual sea el idioma de la app.
static void name_en(const Title *t, char *out, size_t n) {
    static struct { uint32_t lo; char nm[80]; } C[600]; static int nC; static char xb[16384];
    for (int i = 0; i < nC; i++) if (C[i].lo == t->lo) { snprintf(out, n, "%s", C[i].nm); return; }
    snprintf(out, n, "%s", t->name);
    char p[160]; snprintf(p, sizeof p, "%s:/usr/title/00050000/%08x/meta/meta.xml", t->usb ? "usb" : "mlc", (unsigned)t->lo);
    FILE *f = fopen(p, "rb");
    if (f) {
        size_t r = fread(xb, 1, sizeof xb - 1, f); fclose(f); xb[r] = 0;
        char *q = strstr(xb, "<longname_en"); if (q && (q = strchr(q, '>'))) { q++; char *e = strstr(q, "</"); if (e && e > q) { size_t l = e - q; if (l >= n) l = n - 1; memcpy(out, q, l); out[l] = 0; for (char *w = out; *w; w++) if (*w == '\n' || *w == '\r') *w = ' '; } }
    }
    if (nC < 600) { C[nC].lo = t->lo; snprintf(C[nC].nm, sizeof C[nC].nm, "%s", out); nC++; }
}
// Carpeta Save/<juego>. Si otro juego ya usa ese nombre (otra region), se anade el id.
static void game_dir(const Title *t, bool ascii, char *out, size_t n) {
    char en[96], base[96]; name_en(t, en, sizeof en); folder_name(en, t->lo, ascii, base, sizeof base);
    snprintf(out, n, "%s/%s", SAVEDIR, base); uint32_t lo;
    if (read_id(out, &lo) && lo != t->lo) snprintf(out, n, "%s/%s [%08X]", SAVEDIR, base, (unsigned)t->lo);
}
static int count_copies(const Title *t) {
    char g[300]; int n = 0;
    for (int a = 0; a < 2; a++) {
        game_dir(t, a == 1, g, sizeof g); DIR *d = opendir(g); if (!d) continue; struct dirent *e;
        while ((e = readdir(d))) if (!strncasecmp(e->d_name, "Copia ", 6) || !strncasecmp(e->d_name, "Copy ", 5)) n++;
        closedir(d); break;
    }
    return n;
}
// Crea la siguiente "Copia N" libre del juego.
static bool make_copy_dir(const Title *t, char *out, size_t n) {
    mkdir(APPDIR, 0777); mkdir(SAVEDIR, 0777);
    for (int a = 0; a < 2; a++) {
        char g[300]; game_dir(t, a == 1, g, sizeof g);
        if (mkdir(g, 0777) != 0 && !exists(g)) continue;      // la SD rechazo el nombre: probar la version basica
        uint32_t lo; if (!read_id(g, &lo)) { char p[340]; snprintf(p, sizeof p, "%s/%s", g, IDFILE); FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%08x\n", (unsigned)t->lo); fclose(f); } }
        for (int i = 1; i < 1000; i++) {
            char old[400]; snprintf(old, sizeof old, "%s/Copia %d", g, i);
            snprintf(out, n, "%s/Copy %d", g, i);
            if (exists(out) || exists(old)) continue;
            return mkdir(out, 0777) == 0;
        }
    }
    return false;
}
static void write_info(const char *copy, const char *what) {
    char p[420], when[32] = ""; snprintf(p, sizeof p, "%s/%s", copy, INFOFILE);
    time_t now = time(NULL); struct tm *tm = localtime(&now); if (tm) strftime(when, sizeof when, "%d/%m/%Y %H:%M", tm);
    FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%s\n%s\n", when, what); fclose(f); }
}
static uint64_t tree_size(const char *path, int depth) {
    DIR *d = opendir(path); if (!d || depth > 12) { if (d) closedir(d); return 0; }
    struct dirent *e; uint64_t tot = 0;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[512]; snprintf(p, sizeof p, "%s/%s", path, e->d_name); struct stat st;
        if (stat(p, &st) != 0) continue;
        tot += S_ISDIR(st.st_mode) ? tree_size(p, depth + 1) : (uint64_t)st.st_size;
    }
    closedir(d); return tot;
}
static void draw_extract(Cp *c) {
    header(c->import ? TR("Importando partida") : TR("Exportando partidas"), c->name, false);
    card(140, 160, 1000, 300, 26, C_CARDBG);
    char b[96], f[32], t[32];
    if (c->nocancel) snprintf(b, sizeof b, TR("Escribiendo en el juego...")); else if (c->import) snprintf(b, sizeof b, TR("Guardando respaldo de la partida actual...")); else snprintf(b, sizeof b, TR("Juego %d de %d"), c->idx, c->count); txt(F_S, b, 190, 190, C_ACC, 0);
    double frac = c->total ? (double)c->done / (double)c->total : 0; if (frac > 1) frac = 1;
    snprintf(b, sizeof b, "%.0f%%", frac * 100.0); txt(F_XL, b, W / 2, 220, C_TXT, 1);
    bar(190, 305, 900, 44, frac, C_ACC, C_ACC2, true);
    fmt_size(c->done, f, sizeof f); fmt_size(c->total, t, sizeof t);
    snprintf(b, sizeof b, TR("%s de %s"), f, t); txt(F_M, b, 190, 376, C_TXT, 0);
    snprintf(b, sizeof b, TR("%u archivos"), (unsigned)c->files); txt(F_M, b, 1090, 376, C_DIM, 2);
    footer_bar(NULL, 0, c->nocancel ? TR("No apagues la consola ni quites la SD") : TR("Manten B para cancelar. No apagues la consola ni quites la SD"));
    SDL_RenderPresent(R);
}
static void copy_tick(Cp *c) {
    uint32_t now = SDL_GetTicks(); if (now - c->last < 120) return;
    c->last = now; SDL_Event ev; while (SDL_PollEvent(&ev)) {}
    draw_extract(c);
    if (!c->nocancel && user_cancel()) c->err = 3;
}
// El juego debe poder leer y escribir lo importado.
static void open_perms(const char *path) { if (!g_fsa) return; char v[560]; to_vol(path, v, sizeof v); FSAChangeMode(g_fsa, v, (FSMode)0x666); }
static void copy_tree(const char *src, const char *dst, Cp *c, int depth) {
    if (depth > 12) { c->err = 1; return; }
    DIR *d = opendir(src); if (!d) { c->err = 1; return; }
    struct dirent *e;
    while (!c->err && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || (depth == 0 && !strcmp(e->d_name, INFOFILE))) continue;
        char a[512], b[512]; snprintf(a, sizeof a, "%s/%s", src, e->d_name); snprintf(b, sizeof b, "%s/%s", dst, e->d_name);
        struct stat st; if (stat(a, &st) != 0) { c->err = 1; break; }
        if (S_ISDIR(st.st_mode)) {
            if (mkdir(b, 0777) != 0 && !exists(b)) { c->err = 2; break; }
            if (c->nocancel) open_perms(b);
            copy_tree(a, b, c, depth + 1); continue;
        }
        FILE *in = fopen(a, "rb"); if (!in) { c->err = 1; break; }
        FILE *out = fopen(b, "wb"); if (!out) { fclose(in); c->err = 2; break; }
        size_t r;
        while (!c->err && (r = fread(c->buf, 1, 1 << 18, in)) > 0) {
            if (fwrite(c->buf, 1, r, out) != r) c->err = 2; else { c->done += r; copy_tick(c); }
        }
        if (!c->err && ferror(in)) c->err = 1;
        fclose(in); if (fclose(out) != 0 && !c->err) c->err = 2;
        if (!c->err) { if (c->nocancel) open_perms(b); c->files++; copy_tick(c); }
    }
    closedir(d);
}
static void scan_saves(void) {
    nSV = 0; char p[140];
    for (int i = 0; i < nT && nSV < MAXT; i++) {
        if (!T[i].usb) continue;
        Exp *x = &EX[nSV]; memset(x, 0, sizeof *x); x->t = i;
        save_path("usb", T[i].lo, p, sizeof p);
        if (!exists(p)) { save_path("mlc", T[i].lo, p, sizeof p); x->mlc = true; }
        char u[160]; snprintf(u, sizeof u, "%s/user", p);
        if (!exists(u)) continue;
        x->na = list_accounts(u, x->acc, MAXACC);
        char c[180]; snprintf(c, sizeof c, "%s/common", u); x->common = exists(c);
        if (!x->na && !x->common) continue;
        x->size = tree_size(u, 0); x->copies = count_copies(&T[i]); nSV++;
    }
}
static int marked_count(void) { int n = 0; for (int i = 0; i < nSV; i++) n += EX[i].marked; return n; }
// Junta los usuarios de los juegos marcados para la pantalla "que exportar".
static void collect_accounts(void) {
    nACC = 0; who_common = false; whosel = whotop = 0;
    for (int i = 0; i < nSV; i++) {
        if (!EX[i].marked) continue;
        if (EX[i].common) who_common = true;
        for (int a = 0; a < EX[i].na && nACC < MAXACC; a++) {
            bool seen = false; for (int j = 0; j < nACC; j++) if (!strcasecmp(ACC[j].id, EX[i].acc[a])) seen = true;
            if (!seen) { snprintf(ACC[nACC].id, 12, "%s", EX[i].acc[a]); account_name(ACC[nACC].id, ACC[nACC].name, sizeof ACC[0].name); nACC++; }
        }
    }
}
// who: 0 = todo, 1..nACC = un usuario (+ datos comunes), nACC + 1 = solo datos comunes. Exporta los juegos marcados.
static void export_saves(int who, char *out, size_t n) {
    if (!sys.sd) { snprintf(out, n, TR("No se detecta la tarjeta SD.")); return; }
    uint8_t *buf = (uint8_t *)memalign(0x40, 1 << 18);
    if (!buf) { snprintf(out, n, TR("Sin memoria para copiar.")); return; }
    int ok = 0, bad = 0, skip = 0, err = 0, count = marked_count(), idx = 0; char last[200] = "";
    const char *user = who >= 1 && who <= nACC ? ACC[who - 1].id : NULL;
    for (int k = 0; k < nSV && err != 3; k++) {
        if (!EX[k].marked) continue;
        const Exp *x = &EX[k]; const Title *t = &T[x->t]; idx++;
        // que carpetas de user/ se copian
        char part[MAXACC + 1][12]; int np = 0;
        for (int a = 0; a < x->na; a++) if (who == 0 || (user && !strcasecmp(user, x->acc[a]))) snprintf(part[np++], 12, "%s", x->acc[a]);
        if (x->common) snprintf(part[np++], 12, "common");
        bool has_user = false; for (int a = 0; a < x->na; a++) if (user && !strcasecmp(user, x->acc[a])) has_user = true;
        if (!np || (user && !has_user)) { skip++; continue; }
        char base[140], src[180], sub[160], dst[360], to[400];
        save_path(x->mlc ? "mlc" : "usb", t->lo, base, sizeof base);
        Cp c = {0}; c.buf = buf; c.name = t->name; c.idx = idx; c.count = count;
        for (int i = 0; i < np; i++) { snprintf(src, sizeof src, "%s/user/%s", base, part[i]); c.total += tree_size(src, 1); }
        if (!make_copy_dir(t, dst, sizeof dst)) { bad++; err = 2; continue; }
        draw_extract(&c);
        for (int i = 0; i < np && !c.err; i++) {
            snprintf(src, sizeof src, "%s/user/%s", base, part[i]); snprintf(to, sizeof to, "%s/%s", dst, part[i]);
            if (mkdir(to, 0777) != 0 && !exists(to)) { c.err = 2; break; }
            copy_tree(src, to, &c, 1);
        }
        if (c.err) { err = c.err; if (c.err != 3) bad++; rm_rf(dst); continue; }
        { char an[48]; if (user) snprintf(an, sizeof an, "%s", ACC[who - 1].name); else an[0] = 0;
          if (!strncmp(an, "Usuario ", 8)) { char t2[48]; snprintf(t2, sizeof t2, "User %s", an + 8); snprintf(an, sizeof an, "%s", t2); }
          if (user) snprintf(sub, sizeof sub, "%s%s", an, x->common ? TR_EN(" + comunes") : "");
          else snprintf(sub, sizeof sub, "%s", who == 0 ? TR_EN("Todo") : TR_EN("Solo datos comunes")); }
        write_info(dst, sub);
        ok++; snprintf(last, sizeof last, "%s", dst + strlen(SAVEDIR) + 1);
    }
    free(buf);
    if (g_fsa) FSAFlushVolume(g_fsa, "/vol/external01");
    while (read_hold() & K_B) SDL_Delay(20);        // que la B de cancelar no cierre tambien el aviso
    if (err == 3) snprintf(out, n, TR("Exportacion cancelada. Juegos exportados antes de cancelar: %d."), ok);
    else if (bad) snprintf(out, n, TR("Exportados: %d. Con error: %d (%s). Revisa el espacio de la SD."), ok, bad, err == 1 ? TR("lectura") : TR("escritura"));
    else if (ok == 1 && !skip) snprintf(out, n, TR("Partida exportada en Save/%.150s"), last);
    else if (skip) snprintf(out, n, TR("Juegos exportados: %d. Omitidos por no tener datos de esa seleccion: %d."), ok, skip);
    else snprintf(out, n, TR("Se exportaron las partidas de %d juegos a la carpeta Save."), ok);
}

// ---------- importar partida ----------
// Devuelve una copia de Save/ a su juego. Solo se escribe user/ (cuentas y "common"); meta/ del juego no se toca.
// dir: carpeta (dentro de Partidas) que contiene las carpetas de usuario y common.
typedef struct { char dir[180], label[160], info[96]; int game; } Imp;          // game: indice en T[] o -1
static Imp IM[300]; static int nIM, imsel, imtop, impopt;
static int cmp_imp(const void *a, const void *b) { return strcasecmp(((const Imp *)a)->label, ((const Imp *)b)->label); }
static int match_game(const char *dir) {
    char p[400]; snprintf(p, sizeof p, "%s/%s", SAVEDIR, dir); uint32_t lo;
    if (read_id(p, &lo)) { for (int i = 0; i < nT; i++) if (T[i].usb && T[i].lo == lo) return i; return -1; }
    // copias antiguas sin archivo de id: se busca por el nombre de la carpeta, sin el " (2)"
    char base[180]; snprintf(base, sizeof base, "%s", dir);
    char *q = strrchr(base, '(');
    if (q && q > base + 1 && q[-1] == ' ' && isdigit((unsigned char)q[1]) && base[strlen(base) - 1] == ')') q[-1] = 0;
    for (int i = 0; i < nT; i++) {
        if (!T[i].usb) continue;
        for (int a = 0; a < 2; a++) { char n[96]; folder_name(T[i].name, T[i].lo, a == 1, n, sizeof n); if (!strcasecmp(n, base)) return i; }
    }
    return -1;
}
static void add_import(const char *game, const char *sub, int idx) {
    if (nIM >= 300) return; Imp *m = &IM[nIM]; memset(m, 0, sizeof *m); m->game = idx;
    snprintf(m->dir, sizeof m->dir, "%s/%s", game, sub);
    bool old = !strcmp(sub, "user");
    snprintf(m->label, sizeof m->label, "%.130s  -  %s", game, old ? TR("Copia antigua") : sub);
    char p[420], when[40] = "", what[64] = ""; snprintf(p, sizeof p, "%s/%s/%s", SAVEDIR, m->dir, INFOFILE);
    FILE *f = fopen(p, "r");
    if (f) { if (fgets(when, sizeof when, f)) { if (!fgets(what, sizeof what, f)) what[0] = 0; } fclose(f); }
    when[strcspn(when, "\r\n")] = 0; what[strcspn(what, "\r\n")] = 0;
    snprintf(m->info, sizeof m->info, "%s%s%s", when, *when && *what ? "  |  " : "", what);
    nIM++;
}
static void scan_imports(void) {
    nIM = 0; DIR *d = opendir(SAVEDIR); if (!d) return; struct dirent *e;
    while ((e = readdir(d)) && nIM < 300) {
        if (e->d_name[0] == '.' || strlen(e->d_name) >= 130) continue;
        char g[400]; snprintf(g, sizeof g, "%s/%s", SAVEDIR, e->d_name);
        DIR *gd = opendir(g); if (!gd) continue; struct dirent *s2; int idx = match_game(e->d_name);
        while ((s2 = readdir(gd)))
            if (!strcmp(s2->d_name, "user") || ((!strncasecmp(s2->d_name, "Copia ", 6) || !strncasecmp(s2->d_name, "Copy ", 5)) && strlen(s2->d_name) < 16)) add_import(e->d_name, s2->d_name, idx);
        closedir(gd);
    }
    closedir(d); qsort(IM, nIM, sizeof(Imp), cmp_imp);
}
// Quita del destino lo que no esta en la copia (solo se llama cuando todo se escribio bien).
static void prune(const char *src, const char *dst, int depth) {
    for (int pass = 0; pass < 64 && depth <= 12; pass++) {
        DIR *d = opendir(dst); if (!d) return; struct dirent *e; char extra[512]; bool found = false;
        while ((e = readdir(d))) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char a[512]; snprintf(a, sizeof a, "%s/%s", src, e->d_name);
            if (!exists(a)) { snprintf(extra, sizeof extra, "%s/%s", dst, e->d_name); found = true; break; }
        }
        if (!found) {
            rewinddir(d);
            while ((e = readdir(d))) {
                if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
                char a[512], b[512]; snprintf(a, sizeof a, "%s/%s", src, e->d_name); snprintf(b, sizeof b, "%s/%s", dst, e->d_name);
                struct stat st; if (stat(b, &st) == 0 && S_ISDIR(st.st_mode)) prune(a, b, depth + 1);
            }
            closedir(d); return;
        }
        closedir(d); rm_rf(extra);
    }
}
// Copia src (cuentas y common de una copia) sobre dst (user/ del juego). map: nombre de cuenta en el destino.
static bool write_user(const char *src, const char *dst, char acc[][12], char map[][12], int na, Cp *c) {
    for (int i = 0; i <= na && !c->err; i++) {
        char a[420], b[200];
        snprintf(a, sizeof a, "%s/%s", src, i < na ? acc[i] : "common");
        snprintf(b, sizeof b, "%s/%s", dst, i < na ? map[i] : "common");
        if (!exists(a)) continue;
        if (mkdir(b, 0777) != 0 && !exists(b)) { c->err = 2; break; }
        open_perms(b); copy_tree(a, b, c, 1);
        if (!c->err) prune(a, b, 0);
    }
    return !c->err;
}
static void import_save(const Imp *m, char *out, size_t n) {
    const Title *t = &T[m->game];
    char cur_[140], src[420], dst[160], bak[360];
    save_path("usb", t->lo, cur_, sizeof cur_); const char *mnt = "usb";
    if (!exists(cur_)) { save_path("mlc", t->lo, cur_, sizeof cur_); mnt = "mlc"; }
    snprintf(dst, sizeof dst, "%s/user", cur_);
    if (!exists(dst)) { snprintf(out, n, TR("Este juego aun no tiene partida. Abrelo, guarda una vez y vuelve a importar.")); return; }
    snprintf(src, sizeof src, "%s/%s", SAVEDIR, m->dir);
    // cuentas: la misma si existe; si la copia y el juego tienen una sola, se pasa a la del juego
    char acc[16][12], have[16][12], map[16][12];
    int na = list_accounts(src, acc, 16), nh = list_accounts(dst, have, 16);
    char com[440]; snprintf(com, sizeof com, "%s/common", src);
    if (!na && !exists(com)) { snprintf(out, n, TR("Esa copia esta vacia. No se cambio nada.")); return; }
    for (int i = 0; i < na; i++) {
        bool same = false; for (int j = 0; j < nh; j++) if (!strcasecmp(acc[i], have[j])) same = true;
        if (same) snprintf(map[i], 12, "%s", acc[i]);
        else if (na == 1 && nh == 1) snprintf(map[i], 12, "%s", have[0]);
        else { snprintf(out, n, TR("La cuenta %s de la copia no tiene partida en este juego. Guarda una vez con tu usuario e intenta de nuevo."), acc[i]); return; }
    }
    uint8_t *buf = (uint8_t *)memalign(0x40, 1 << 18);
    if (!buf) { snprintf(out, n, TR("Sin memoria para copiar.")); return; }
    // 1) respaldo de lo que hay ahora
    Cp c = {0}; c.buf = buf; c.name = t->name; c.import = true; c.total = tree_size(dst, 0);
    if (!make_copy_dir(t, bak, sizeof bak)) c.err = 2;
    else { draw_extract(&c); copy_tree(dst, bak, &c, 0); }
    if (c.err) {
        if (c.err != 2 || exists(bak)) rm_rf(bak);
        free(buf); snprintf(out, n, c.err == 3 ? TR("Importacion cancelada. No se cambio nada.") : TR("No se pudo guardar el respaldo, asi que no se cambio nada. Revisa la SD.")); return;
    }
    write_info(bak, "Backup before importing");
    // 2) escribir la copia elegida (sin cancelar: no se deja a medias)
    Cp w = {0}; w.buf = buf; w.name = t->name; w.import = true; w.nocancel = true; w.total = tree_size(src, 0);
    bool ok = write_user(src, dst, acc, map, na, &w), undone = false;
    if (!ok) {      // 3) si fallo, volver a poner el respaldo
        char ba[16][12]; int nb = list_accounts(bak, ba, 16);
        Cp r = {0}; r.buf = buf; r.name = t->name; r.import = true; r.nocancel = true; r.total = tree_size(bak, 0);
        undone = write_user(bak, dst, ba, ba, nb, &r);
    }
    free(buf);
    if (g_fsa) { FSAFlushVolume(g_fsa, !strcmp(mnt, "usb") ? "/vol/storage_usb01" : "/vol/storage_mlc01"); FSAFlushVolume(g_fsa, "/vol/external01"); }
    const char *bn = bak + strlen(SAVEDIR) + 1;
    if (ok) snprintf(out, n, TR("Partida importada. La anterior quedo en Save/%.90s"), bn);
    else if (undone) snprintf(out, n, TR("Error al importar. Se restauro la partida anterior."));
    else snprintf(out, n, TR("Error al importar. Importa el respaldo Save/%.90s"), bn);
}

// ---------- prueba de mandos ----------
typedef struct { const char *label; uint32_t mask; int x, y, w; } PB;       // x, y = centro
static const PB PB_GAMEPAD[] = {
    {"ZL", VPAD_BUTTON_ZL, 190, 192, 150}, {"L", VPAD_BUTTON_L, 190, 244, 150}, {"ZR", VPAD_BUTTON_ZR, 1090, 192, 150}, {"R", VPAD_BUTTON_R, 1090, 244, 150},
    {"Arriba", VPAD_BUTTON_UP, 360, 458, 92}, {"Izq.", VPAD_BUTTON_LEFT, 292, 508, 80}, {"Der.", VPAD_BUTTON_RIGHT, 428, 508, 80}, {"Abajo", VPAD_BUTTON_DOWN, 360, 558, 92},
    {"X", VPAD_BUTTON_X, 920, 458, 68}, {"Y", VPAD_BUTTON_Y, 852, 508, 68}, {"A", VPAD_BUTTON_A, 988, 508, 68}, {"B", VPAD_BUTTON_B, 920, 558, 68},
    {"-", VPAD_BUTTON_MINUS, 560, 250, 80}, {"+", VPAD_BUTTON_PLUS, 720, 250, 80}, {"L3", VPAD_BUTTON_STICK_L, 560, 320, 80}, {"R3", VPAD_BUTTON_STICK_R, 720, 320, 80}};
static const PB PB_PRO[] = {
    {"ZL", WPAD_PRO_BUTTON_ZL, 190, 192, 150}, {"L", WPAD_PRO_BUTTON_L, 190, 244, 150}, {"ZR", WPAD_PRO_BUTTON_ZR, 1090, 192, 150}, {"R", WPAD_PRO_BUTTON_R, 1090, 244, 150},
    {"Arriba", WPAD_PRO_BUTTON_UP, 360, 458, 92}, {"Izq.", WPAD_PRO_BUTTON_LEFT, 292, 508, 80}, {"Der.", WPAD_PRO_BUTTON_RIGHT, 428, 508, 80}, {"Abajo", WPAD_PRO_BUTTON_DOWN, 360, 558, 92},
    {"X", WPAD_PRO_BUTTON_X, 920, 458, 68}, {"Y", WPAD_PRO_BUTTON_Y, 852, 508, 68}, {"A", WPAD_PRO_BUTTON_A, 988, 508, 68}, {"B", WPAD_PRO_BUTTON_B, 920, 558, 68},
    {"-", WPAD_PRO_BUTTON_MINUS, 560, 250, 80}, {"+", WPAD_PRO_BUTTON_PLUS, 720, 250, 80}, {"L3", WPAD_PRO_BUTTON_STICK_L, 560, 320, 80}, {"R3", WPAD_PRO_BUTTON_STICK_R, 720, 320, 80}};
static const PB PB_CLASSIC[] = {
    {"ZL", WPAD_CLASSIC_BUTTON_ZL, 190, 192, 150}, {"L", WPAD_CLASSIC_BUTTON_L, 190, 244, 150}, {"ZR", WPAD_CLASSIC_BUTTON_ZR, 1090, 192, 150}, {"R", WPAD_CLASSIC_BUTTON_R, 1090, 244, 150},
    {"Arriba", WPAD_CLASSIC_BUTTON_UP, 360, 458, 92}, {"Izq.", WPAD_CLASSIC_BUTTON_LEFT, 292, 508, 80}, {"Der.", WPAD_CLASSIC_BUTTON_RIGHT, 428, 508, 80}, {"Abajo", WPAD_CLASSIC_BUTTON_DOWN, 360, 558, 92},
    {"X", WPAD_CLASSIC_BUTTON_X, 920, 458, 68}, {"Y", WPAD_CLASSIC_BUTTON_Y, 852, 508, 68}, {"A", WPAD_CLASSIC_BUTTON_A, 988, 508, 68}, {"B", WPAD_CLASSIC_BUTTON_B, 920, 558, 68},
    {"-", WPAD_CLASSIC_BUTTON_MINUS, 560, 250, 80}, {"+", WPAD_CLASSIC_BUTTON_PLUS, 720, 250, 80}};
static const PB PB_REMOTE[] = {       // los dos ultimos (C y Z) solo con Nunchuk
    {"Arriba", WPAD_BUTTON_UP, 360, 458, 92}, {"Izq.", WPAD_BUTTON_LEFT, 292, 508, 80}, {"Der.", WPAD_BUTTON_RIGHT, 428, 508, 80}, {"Abajo", WPAD_BUTTON_DOWN, 360, 558, 92},
    {"A", WPAD_BUTTON_A, 988, 458, 68}, {"B", WPAD_BUTTON_B, 988, 558, 68}, {"1", WPAD_BUTTON_1, 852, 458, 68}, {"2", WPAD_BUTTON_2, 852, 558, 68},
    {"-", WPAD_BUTTON_MINUS, 560, 250, 80}, {"+", WPAD_BUTTON_PLUS, 720, 250, 80}, {"C", WPAD_BUTTON_C, 190, 192, 150}, {"Z", WPAD_BUTTON_Z, 190, 244, 150}};
typedef struct { const char *name; const PB *b; int nb, sticks; uint32_t hold, bmask; float lx, ly, rx, ry; } PadView;
static int pt_sel; static uint32_t pt_tested[5], pt_prev[5], pt_t0;
static const char *pt_kind[5];
// id 0 = GamePad, 1..4 = canales de mando.
static bool pad_view(int id, PadView *v) {
    memset(v, 0, sizeof *v);
    #define SET(nm, tab, n, st) do { v->name = nm; v->b = tab; v->nb = n; v->sticks = st; } while (0)
    if (id == 0) {
        if (!pad_von) return false;
        SET("GamePad", PB_GAMEPAD, 16, 2); v->hold = pad_v.hold; v->bmask = VPAD_BUTTON_B;
        v->lx = pad_v.leftStick.x; v->ly = pad_v.leftStick.y; v->rx = pad_v.rightStick.x; v->ry = pad_v.rightStick.y; return true;
    }
    int ch = id - 1; if (!pad_on[ch]) return false; const KPADStatus *k = &pad_k[ch];
    switch (pad_ext[ch]) {
    case WPAD_EXT_PRO_CONTROLLER:
        SET(TR("Mando Pro"), PB_PRO, 16, 2); v->hold = k->pro.hold; v->bmask = WPAD_PRO_BUTTON_B;
        v->lx = k->pro.leftStick.x; v->ly = k->pro.leftStick.y; v->rx = k->pro.rightStick.x; v->ry = k->pro.rightStick.y; break;
    case WPAD_EXT_CLASSIC: case WPAD_EXT_MPLUS_CLASSIC:
        SET(TR("Mando Clasico"), PB_CLASSIC, 14, 2); v->hold = k->classic.hold; v->bmask = WPAD_CLASSIC_BUTTON_B;
        v->lx = k->classic.leftStick.x; v->ly = k->classic.leftStick.y; v->rx = k->classic.rightStick.x; v->ry = k->classic.rightStick.y; break;
    case WPAD_EXT_NUNCHUK: case WPAD_EXT_MPLUS_NUNCHUK:
        SET("Wii Remote + Nunchuk", PB_REMOTE, 12, 1); v->hold = k->hold | k->nunchuk.hold; v->bmask = WPAD_BUTTON_B;
        v->lx = k->nunchuk.stick.x; v->ly = k->nunchuk.stick.y; break;
    default:
        SET("Wii Remote", PB_REMOTE, 10, 0); v->hold = k->hold; v->bmask = WPAD_BUTTON_B; break;
    }
    #undef SET
    return true;
}
static void pt_reset(void) { memset(pt_tested, 0, sizeof pt_tested); memset(pt_prev, 0, sizeof pt_prev); memset(pt_kind, 0, sizeof pt_kind); pt_sel = 0; pt_t0 = 0; }
static void pt_stick(int cx, const char *name, float x, float y) {
    rrect(cx - 66, 292, 132, 132, 66, C_LINE); rrect(cx - 63, 295, 126, 126, 63, C_CARDBG);
    rrect(cx - 1, 306, 2, 104, 1, C_LINE); rrect(cx - 52, 357, 104, 2, 1, C_LINE);
    float px = x > 1 ? 1 : (x < -1 ? -1 : x), py = y > 1 ? 1 : (y < -1 ? -1 : y);
    rrect(cx + (int)(px * 46) - 15, 358 - (int)(py * 46) - 15, 30, 30, 15, C_SEL);
    char b[64]; snprintf(b, sizeof b, "%s   X %+.2f  Y %+.2f", name, x, y); txt(F_XS, b, cx, 270 - 2, C_DIM, 1);
}
// Devuelve true cuando hay que salir (mantener B 2 segundos en cualquier mando).
static bool pad_test_screen(void) {
    PadView v[5]; bool on[5]; bool holding_b = false; uint32_t now = SDL_GetTicks();
    for (int i = 0; i < 5; i++) {
        on[i] = pad_view(i, &v[i]);
        if (!on[i]) { pt_prev[i] = 0; pt_kind[i] = NULL; continue; }
        if (pt_kind[i] != v[i].name) { pt_tested[i] = 0; pt_kind[i] = v[i].name; }
        if (v[i].hold & v[i].bmask) holding_b = true;
        for (int j = 0; j < v[i].nb; j++) if (v[i].hold & v[i].b[j].mask) pt_tested[i] |= 1u << j;
        if (v[i].hold & ~pt_prev[i]) pt_sel = i;        // se muestra el ultimo mando que se uso
        pt_prev[i] = v[i].hold;
    }
    if (!on[pt_sel]) for (int i = 4; i >= 0; i--) if (on[i]) pt_sel = i;
    int x = 40;
    for (int i = 0; i < 5; i++) {
        if (!on[i]) continue;
        char l[48]; if (i) snprintf(l, sizeof l, "%s (%d)", v[i].name, i); else snprintf(l, sizeof l, "%s", v[i].name);
        int w = tw(F_S, l) + 48; if (w > 290) w = 290;
        if (button(x, 112, w, 42, l, i == pt_sel ? BS_PRI : BS_SEC, true, false, 0)) pt_sel = i;
        x += w + 12;
    }
    if (!on[pt_sel]) { card(240, 260, 800, 180, 24, C_CARDBG); tblock(TR("No se detecta ningun mando. Enciende uno para probarlo."), 280, 290, 720, 120, 30, 15, false, C_DIM, 1, 1); }
    else {
        const PadView *p = &v[pt_sel]; int done = 0;
        for (int j = 0; j < p->nb; j++) {
            const PB *b = &p->b[j]; bool down = (p->hold & b->mask) != 0, was = (pt_tested[pt_sel] >> j) & 1; done += was;
            int bx = b->x - b->w / 2, by = b->y - 22;
            rrect(bx, by, b->w, 44, 14, down ? C_SEL : (was ? C_OK : C_LINE));
            if (!down) rrect(bx + 3, by + 3, b->w - 6, 38, 11, C_CARDBG);
            txt(F_S, b->label, b->x, by + 8, down ? C_WHITE : C_TXT, 1);
        }
        if (p->sticks > 0) pt_stick(190, p->sticks == 1 ? "Nunchuk" : TR("Stick izq."), p->lx, p->ly);
        if (p->sticks > 1) pt_stick(1090, TR("Stick der."), p->rx, p->ry);
        char b[64]; snprintf(b, sizeof b, TR("Botones probados: %d de %d"), done, p->nb);
        txt(F_M, b, W / 2, 392, done == p->nb ? C_OK : C_TXT, 1);
        if (pt_sel == 0) {
            if (rt_down) { snprintf(b, sizeof b, TR("Pantalla tactil: %d, %d"), (int)rt_x, (int)rt_y); txt(F_S, b, W / 2, 436, C_ACC, 1); rrect((int)rt_x - 14, (int)rt_y - 14, 28, 28, 14, (Col){0, 160, 210, 170}); }
            else txt(F_S, TR("Toca la pantalla para probarla"), W / 2, 436, C_DIM, 1);
        }
    }
    footer_bar(NULL, 0, "");
    txt(F_S, TR("Manten B durante 2 segundos para salir"), 32, H - FOOT_H + 20, C_DIM, 0);
    bool out = button(W - 208, H - FOOT_H + 14, 180, 56, TR("Salir"), BS_PRI, true, false, 0);
    if (!holding_b) pt_t0 = 0;
    else {
        if (!pt_t0) pt_t0 = now ? now : 1;
        bar(560, H - FOOT_H + 30, 300, 24, (now - pt_t0) / 2000.0, C_ACC, C_ACC2, false);
        if (now - pt_t0 >= 2000) out = true;
    }
    return out;
}

// ---------- UI ----------
// ---------- test de velocidad de la SD y del disco duro ----------
// Escribe un archivo temporal (se borra al terminar) en bloques de 1 MiB y lo vuelve a leer, midiendo MB/s de cada fase.
typedef struct {
    volatile int run, cancel, dev, phase;                     // phase: 0 nada, 1 escribiendo, 2 leyendo
    volatile uint64_t cur, total, t0;
    double w[2], r[2]; char note[2][100], freeinfo[2][48];
    volatile int gen; volatile uint64_t fr[2]; volatile int frok[2];   // espacio libre consultado en segundo plano (gen evita mezclar hilos viejos)
} Bench;
static Bench BN; static int bn_szi = 1; static const int BN_SZ[4] = {128, 256, 512, 1024};
static const char *BN_VOL[2] = {"/vol/external01", "/vol/storage_usb01"};
static int bench_info_thread(void *arg) {
    int gen = (int)(intptr_t)arg;
    for (int d = 0; d < 2 && gen == BN.gen; d++) {
        if (!(d == 0 ? sys.sd : sys.usb) || !g_fsa) continue;
        uint64_t fr = 0;
        if (FSAGetFreeSpaceSize(g_fsa, BN_VOL[d], &fr) == FS_ERROR_OK && gen == BN.gen) {
            char a[32], t[48]; fmt_size(fr, a, sizeof a); snprintf(t, sizeof t, TR("Libre: %s"), a);
            BN.fr[d] = fr; BN.frok[d] = 1; memcpy(BN.freeinfo[d], t, sizeof t);
        }
    }
    return 0;
}
// Rapido: no bloquea la interfaz. La consulta de espacio libre (lenta en FAT32 grandes) corre en un hilo aparte.
static void bench_info(void) {
    BN.gen++;
    for (int d = 0; d < 2; d++) { BN.freeinfo[d][0] = 0; BN.fr[d] = 0; BN.frok[d] = 0; }
    SDL_Thread *th = SDL_CreateThread(bench_info_thread, "libre", (void *)(intptr_t)BN.gen);
    if (th) SDL_DetachThread(th);
}
static double bench_secs(uint64_t t0) { return (double)(SDL_GetPerformanceCounter() - t0) / (double)SDL_GetPerformanceFrequency(); }
static void bench_one(int d) {
    char path[128];
    if (d == 1) { mkdir("usb:/usr", 0777); mkdir("usb:/usr/tmp", 0777); snprintf(path, sizeof path, "usb:/usr/tmp/Utools_bench.tmp"); }
    else { mkdir(APPDIR, 0777); snprintf(path, sizeof path, APPDIR "/Utools_bench.tmp"); }
    unlink(path);
    uint64_t sz = (uint64_t)BN_SZ[bn_szi] << 20, fr = 0;
    bool have_fr = false;
    if (BN.frok[d]) { fr = BN.fr[d]; have_fr = true; }
    else if (g_fsa && FSAGetFreeSpaceSize(g_fsa, BN_VOL[d], &fr) == FS_ERROR_OK) have_fr = true;
    if (have_fr && fr < sz + (32ULL << 20)) {
        if (fr < (48ULL << 20)) { snprintf(BN.note[d], sizeof BN.note[d], TR("Poco espacio libre para medir.")); return; }
        sz = ((fr - (32ULL << 20)) >> 20) << 20;
        snprintf(BN.note[d], sizeof BN.note[d], TR("Se midio con %d MB (espacio libre limitado)."), (int)(sz >> 20));
    }
    uint32_t *buf = (uint32_t *)memalign(0x40, 1 << 20);
    if (!buf) { snprintf(BN.note[d], sizeof BN.note[d], TR("Sin memoria.")); return; }
    uint32_t x = 12345; for (int i = 0; i < (1 << 18); i++) { x = x * 1664525u + 1013904223u; buf[i] = x; }
    BN.dev = d; BN.total = sz; BN.cur = 0; BN.phase = 1; BN.t0 = SDL_GetPerformanceCounter();
    bool ok = true; FILE *f = fopen(path, "wb");
    if (!f) { snprintf(BN.note[d], sizeof BN.note[d], TR("No se pudo crear el archivo de prueba.")); free(buf); return; }
    for (uint64_t o = 0; o < sz && ok; o += (1 << 20)) {
        if (BN.cancel) { ok = false; break; }
        if (fwrite(buf, 1, 1 << 20, f) != (1 << 20)) { ok = false; snprintf(BN.note[d], sizeof BN.note[d], TR("Error de escritura.")); break; }
        BN.cur = o + (1 << 20);
    }
    if (fflush(f) != 0 && ok) { ok = false; snprintf(BN.note[d], sizeof BN.note[d], TR("Error de escritura.")); }
    fclose(f);
    if (g_fsa) FSAFlushVolume(g_fsa, BN_VOL[d]);                 // que los datos esten de verdad en el disco antes de parar el cronometro
    double sec = bench_secs(BN.t0); if (ok && sec > 0) BN.w[d] = (double)sz / 1048576.0 / sec;
    if (ok && !BN.cancel) {
        BN.cur = 0; BN.phase = 2; BN.t0 = SDL_GetPerformanceCounter(); f = fopen(path, "rb");
        if (!f) { ok = false; snprintf(BN.note[d], sizeof BN.note[d], TR("No se pudo leer el archivo de prueba.")); }
        else {
            uint64_t rd = 0; size_t g;
            while (!BN.cancel && (g = fread(buf, 1, 1 << 20, f)) > 0) { rd += g; BN.cur = rd; }
            fclose(f); sec = bench_secs(BN.t0);
            if (!BN.cancel && rd >= sz && sec > 0) BN.r[d] = (double)rd / 1048576.0 / sec;
            else if (!BN.cancel) snprintf(BN.note[d], sizeof BN.note[d], TR("Error de lectura."));
        }
    }
    unlink(path); free(buf); BN.phase = 0;
}
static int bench_thread(void *arg) {
    (void)arg;
    for (int d = 0; d < 2 && !BN.cancel; d++) {
        if (!(d == 0 ? sys.sd : sys.usb)) { snprintf(BN.note[d], sizeof BN.note[d], d == 0 ? TR("No se detecta la tarjeta SD.") : TR("No se detecta el disco duro WFS.")); continue; }
        bench_one(d);
    }
    BN.phase = 0; BN.run = 0; return 0;
}
static void bench_start(void) {
    BN.cancel = 0; BN.cur = BN.total = 0; BN.phase = 0; BN.dev = 0;
    for (int d = 0; d < 2; d++) { BN.w[d] = BN.r[d] = -1; BN.note[d][0] = 0; }
    BN.run = 1;
    SDL_Thread *th = SDL_CreateThread(bench_thread, "velocidad", NULL);
    if (th) SDL_DetachThread(th); else bench_thread(NULL);
}

// ---------- test de velocidad de Internet (pantalla) ----------
static int nt_szi = 1; static const int NT_SZ[4] = {10, 25, 50, 100};
// Tarjeta de descarga / subida: velocidad en Mbit/s (y MB/s), porcentaje real (bytes movidos / bytes previstos) y barra.
static void net_dir_card(int y, int h, int dir, const char *title) {
    const NTDir *D = &NT.d[dir]; int ph = dir ? NT_UP : NT_DOWN;
    bool live = D->state == NTS_RUN && NT.phase == ph;
    card(140, y, 1000, h, 24, C_CARDBG);
    ico(dir ? 6 : 7, 200, y + 40, C_ACC, C_CARDBG);
    txt(F_M, title, 246, y + 20, C_TXT, 0);
    char sv[120] = "";
    if (D->server[0]) { if (D->conns) snprintf(sv, sizeof sv, TR("%s  -  %d conexiones"), D->server, D->conns); else snprintf(sv, sizeof sv, "%s", D->server); }
    if (sv[0]) txt(F_XS, sv, 1100, y + 28, C_DIM, 2);
    double v = D->state == NTS_OK ? D->mbps : (live ? D->live : -1);
    char val[32] = "-", mb[32] = "", pc[24] = "";
    if (v >= 0) { if (v >= 100) snprintf(val, sizeof val, "%.0f", v); else snprintf(val, sizeof val, "%.1f", v); snprintf(mb, sizeof mb, "%.2f MB/s", v / 8.0); }
    else if (D->state == NTS_ERR) snprintf(val, sizeof val, "--");
    double frac = D->target ? (double)D->bytes / (double)D->target : 0; if (frac > 1) frac = 1;
    if (D->state == NTS_RUN || D->state == NTS_OK || (D->state == NTS_ERR && D->bytes)) snprintf(pc, sizeof pc, "%d %%", (int)(frac * 100.0 + (D->state == NTS_OK && D->bytes >= D->target ? 0.5 : 0)));
    Col vc = D->state == NTS_ERR ? C_BAD : (live ? C_ACC : C_TXT);
    txt(F_XL, val, 190, y + 56, vc, 0);
    int vw = tw(F_XL, val);
    txt(F_M, "Mbps", 190 + vw + 14, y + 76, C_DIM, 0);
    if (mb[0]) txt(F_S, mb, 190 + vw + 14 + tw(F_M, "Mbps") + 24, y + 80, C_DIM, 0);
    if (pc[0]) txt(F_L, pc, 1090, y + 64, live ? C_ACC : C_TXT, 2);
    bar(190, y + 122, 900, 26, frac, C_ACC, C_ACC2, live);
    char dt[96] = "";
    if (D->state == NTS_PEND && !D->note[0]) snprintf(dt, sizeof dt, "%s", NT.run ? TR("Esperando...") : TR("Sin medir"));
    else if (D->target && (D->bytes || D->state == NTS_OK)) snprintf(dt, sizeof dt, TR("%.1f de %.1f MB  -  %.1f s"), D->bytes / 1048576.0, D->target / 1048576.0, D->secs);
    else if (live) snprintf(dt, sizeof dt, TR("Conectando..."));
    if (dt[0]) txt(F_XS, dt, 190, y + 160, C_DIM, 0);
    if (D->note[0]) tblock(D->note, 520, y + 154, 570, 40, 19, 11, false, D->state == NTS_ERR ? C_BAD : C_WARN, 2, 1);
}
static void net_draw(void) {
    // latencia
    card(140, 112, 1000, 88, 24, C_CARDBG);
    ico(19, 200, 112 + 44, C_ACC, C_CARDBG);
    txt(F_M, TR("Latencia (ping)"), 246, 112 + 14, C_TXT, 0);
    if (NT.ping_server[0]) txt(F_XS, NT.ping_server, 246, 112 + 52, C_DIM, 0);
    char pv[48];
    if (NT.ping_state == NTS_OK) {
        snprintf(pv, sizeof pv, "%.0f ms", NT.ping_ms); txt(F_L, pv, 1100, 112 + 12, C_TXT, 2);
        snprintf(pv, sizeof pv, TR("Variacion: %.1f ms"), NT.jitter_ms); txt(F_XS, pv, 1100, 112 + 56, C_DIM, 2);
    } else if (NT.ping_state == NTS_RUN) txt(F_S, TR("Buscando el mejor servidor..."), 1100, 112 + 30, C_ACC, 2);
    else if (NT.ping_state == NTS_ERR) tblock(NT.ping_note, 520, 112 + 10, 570, 68, 22, 12, false, C_BAD, 2, 1);
    else txt(F_S, NT.ping_note[0] ? NT.ping_note : TR("Sin medir"), 1100, 112 + 30, C_DIM, 2);
    net_dir_card(212, 200, NT_DIR_DOWN, TR("Descarga"));
    net_dir_card(424, 200, NT_DIR_UP, TR("Subida"));
}

// ---------- servidor FTP (pantalla) ----------
static bool fs_pass = true, fs_ro = false; static char fs_err[160];
static void ftpsrv_draw(void) {
    card(140, 112, 1000, 270, 24, C_CARDBG);
    ico(11, 200, 112 + 44, C_ACC, C_CARDBG);
    if (!FS.run) {
        txt(F_M, TR("Servidor detenido"), 246, 112 + 22, C_TXT, 0);
        tblock(TR("Pulsa Iniciar para compartir la SD y el USB de la consola con un PC, movil u otra consola. Las dos carpetas aparecen en la raiz como sd y usb."), 190, 112 + 84, 900, 70, 24, 14, false, C_DIM, 0, 0);
        char t[160]; snprintf(t, sizeof t, TR("Contrasena: %s"), fs_pass ? TR("Si (se genera al iniciar)") : TR("No (cualquiera en tu red puede entrar)"));
        txt(F_S, t, 190, 112 + 170, fs_pass ? C_TXT : C_WARN, 0);
        snprintf(t, sizeof t, TR("Modo: %s"), fs_ro ? TR("Solo lectura") : TR("Lectura y escritura"));
        txt(F_S, t, 190, 112 + 210, fs_ro ? C_TXT : C_WARN, 0);
        if (fs_err[0]) tblock(fs_err, 190, 112 + 246, 900, 22, 19, 11, false, C_BAD, 0, 1);
    } else {
        txt(F_M, TR("Servidor activo"), 246, 112 + 22, C_OK, 0);
        char t[200];
        if (FS.ip[0]) snprintf(t, sizeof t, "ftp://%s:%d", FS.ip, FS.port); else snprintf(t, sizeof t, TR("Sin red"));
        txt(F_XL, t, 190, 112 + 74, C_ACC, 0);
        if (!FS.ip[0]) txt(F_XS, TR("No se pudo leer la IP: conecta la consola a tu red (Ajustes > Internet)"), 190, 112 + 140, C_WARN, 0);
        else txt(F_XS, TR("Escribe esta direccion en FileZilla, WinSCP o en el Explorador de archivos del PC"), 190, 112 + 140, C_DIM, 0);
        snprintf(t, sizeof t, TR("Usuario: %s"), FS.user); txt(F_S, t, 190, 112 + 176, C_TXT, 0);
        if (FS.pass[0]) snprintf(t, sizeof t, TR("Contrasena: %s"), FS.pass); else snprintf(t, sizeof t, TR("Sin contrasena"));
        txt(F_S, t, 190, 112 + 214, FS.pass[0] ? C_TXT : C_WARN, 0);
        snprintf(t, sizeof t, "%s  -  USB %s", FS.readonly ? TR("Solo lectura") : TR("Lectura y escritura"), FS.usb ? TR("compartido") : TR("no detectado"));
        txt(F_XS, t, 1090, 112 + 222, C_DIM, 2);
    }
    card(140, 396, 1000, 224, 24, C_CARDBG);
    char a[64], b[64], l[200];
    if (FS.run) {
        fmt_size((uint64_t)FS.kb_in * 1024, a, sizeof a); fmt_size((uint64_t)FS.kb_out * 1024, b, sizeof b);
        snprintf(l, sizeof l, TR("Clientes conectados: %d"), FS.clients); txt(F_M, l, 190, 396 + 24, C_TXT, 0);
        snprintf(l, sizeof l, TR("Recibido (subido a la consola): %s"), a); txt(F_S, l, 190, 396 + 82, C_TXT, 0);
        snprintf(l, sizeof l, TR("Enviado (descargado de la consola): %s"), b); txt(F_S, l, 190, 396 + 122, C_TXT, 0);
        if (FS.last[0]) tblock(FS.last, 190, 396 + 168, 900, 38, 20, 12, false, C_DIM, 0, 1);
    } else {
        tblock(TR("Mientras el servidor este activo no uses el explorador. Al detenerlo o volver, se cierran las conexiones. Solo se usa tu red local: no abras el puerto del router."), 190, 396 + 20, 900, 180, 24, 13, false, C_DIM, 0, 0);
    }
}

enum { S_MENU, S_GAME, S_SAVEQ, S_INSTALL, S_USB, S_MSG, S_ICON, S_UNINST, S_WUPMENU, S_SAVES, S_IMPORT, S_IMPQ, S_EXPWHO, S_TOOLS, S_PADTEST, S_EXPLORER, S_BENCH, S_NET, S_FTPSRV, S_EXTRAS, S_BOTW_SEL, S_BOTW_ED, S_BOTW_VAL, S_BOTW_QUICK, S_BOTW_ADD, S_BOTW_SAVEQ };
#define PW 290            // ancho del panel izquierdo
#define CW 172            // celda de juego
#define CH 186
#define GAP 12
#define ROWS 2
#define LROW 70           // paso de las filas de las listas
#define LVIS 6
static int g_sel, g_top, g_focus, g_psel; static bool g_panel = true; static float g_pv = 1.0f;
// Estado de las pantallas a nivel de archivo: los widgets tactiles lo modifican mientras se dibuja.
static int st = S_MENU, after = S_MENU, wsel, wtop, usel, utop, popt, saveopt, tgt_usb;
static bool show_diag; static char msg[240]; static Title *cur; static int wopt;
static const char *PI[9] = {"Instalar WUP", "Exportar Partidas", "Importar Partida", "Recargar juegos", "Modo oscuro", "Idioma / Language", "Herramientas", "Extras", "Salir"};
static const char *PD[9] = {"Desde SD o EXFAT", "Del disco duro a la SD", "De la SD al juego", "Volver a leer la lista", "", "", "Probar los mandos", "Editor de BOTW y mas", "Volver al menu de la Wii U"};
static const int PIC[9] = {0, 6, 7, 3, 5, 21, 8, 23, 4};
#define LANGFILE APPDIR "/idioma.txt"
static void load_lang(void) {   // "en" o "es"; sin archivo = espanol
    FILE *f = fopen(LANGFILE, "r"); char b[16] = ""; if (f) { if (!fgets(b, sizeof b, f)) b[0] = 0; fclose(f); }
    g_lang = (b[0] == 'e' && b[1] == 'n') ? LANG_EN : LANG_ES;
}
static void save_lang(void) { mkdir(APPDIR, 0777); FILE *f = fopen(LANGFILE, "w"); if (f) { fprintf(f, "%s\n", g_lang == LANG_EN ? "en" : "es"); fclose(f); } }
static void set_lang(int l) { g_lang = l ? LANG_EN : LANG_ES; save_lang(); }
#define THEMEFILE APPDIR "/tema.txt"
static void load_theme(void) { FILE *f = fopen(THEMEFILE, "r"); int v = 0; if (f) { if (fscanf(f, "%d", &v) != 1) v = 0; fclose(f); } apply_theme(v == 1); }
// Borra los registros que dejaron versiones anteriores (ya no se generan).
static void purge_logs(void) {
    static const char *L[] = {APPDIR "/usb_log.txt", APPDIR "/borrado_log.txt", APPDIR "/icono_log.txt", APPDIR "/formato_log.txt", APPDIR "/red.txt"};
    for (int i = 0; i < 5; i++) unlink(L[i]);
}
static void save_theme(void) { mkdir(APPDIR, 0777); FILE *f = fopen(THEMEFILE, "w"); if (f) { fprintf(f, "%d\n", g_dark ? 1 : 0); fclose(f); } }                          // pictograma de cada opcion
typedef struct { Title t; bool delsave; char msg[240]; volatile int state; } UJob;   // desinstalacion en segundo plano
static UJob g_uj;
static int uninst_thread(void *arg) { (void)arg; do_uninstall(&g_uj.t, g_uj.delsave, g_uj.msg, sizeof g_uj.msg); g_uj.state = 2; return 0; }

static int sel_clamp(int s, int n) { return n ? (s < 0 ? n - 1 : (s >= n ? 0 : s)) : 0; }
static void scroll(int sel, int *top, int vis) { if (sel < *top) *top = sel; if (sel >= *top + vis) *top = sel - vis + 1; }
static int grid_cols(void) { return g_panel ? 5 : 6; }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
// Arrastre en una lista: mueve la ventana visible y mantiene la seleccion dentro de ella.
static void list_drag(int x, int y, int w, int h, int n, int vis, int *top, int *sel) {
    int d = t_drag_steps(x, y, w, h, LROW); if (!d || n <= vis) return;
    *top = clampi(*top + d, 0, n - vis); *sel = clampi(*sel, *top, *top + vis - 1);
}

// Etiqueta tipo Wii U: pastilla con borde blanco, degradado azul y brillo superior.
static void tag_pill(int x, int y, const char *s, Col top, Col bot) {
    int w = tw(F_XS, s) + 22, h = 26;
    rrect(x - 3, y - 1, w + 6, h + 6, 16, (Col){10, 50, 80, 38});            // sombra
    rrect(x - 2, y - 2, w + 4, h + 4, 15, C_WHITE);                           // borde blanco
    rrect(x, y, w, h, 13, bot); rrect(x + 1, y + 1, w - 2, h / 2, 12, top);   // degradado en dos tonos
    rrect(x + 5, y + 2, w - 10, 5, 3, (Col){255, 255, 255, 70});              // brillo
    ctext(F_XS, s, x, y + 1, w, h, C_WHITE);
}
// Insignia redonda de "tiene actualizacion o DLC": circulo verde con borde blanco y un "+" dibujado.
static void tag_plus(int cx, int cy) {
    int d = 28;
    rrect(cx - d / 2 - 3, cy - d / 2 + 1, d + 6, d + 6, (d + 6) / 2, (Col){10, 50, 80, 38});
    rrect(cx - d / 2 - 2, cy - d / 2 - 2, d + 4, d + 4, (d + 4) / 2, C_WHITE);
    rrect(cx - d / 2, cy - d / 2, d, d, d / 2, (Col){40, 150, 90, 255}); rrect(cx - d / 2 + 1, cy - d / 2 + 1, d - 2, d / 2, d / 4, C_OK);
    tline(cx - 7, cy, cx + 7, cy, 4, C_WHITE); tline(cx, cy - 7, cx, cy + 7, 4, C_WHITE);
}
// Color propio de cada juego (a partir de su id) para el icono que aun no carga o que no existe.
static void game_tint(uint32_t id, Col *top, Col *bot) {
    float h = (float)((id * 2654435761u) >> 8 & 0xFFFF) / 65536.0f * 6.0f, f = h - floorf(h); int i = (int)h % 6;
    float q = 1.0f - f, v = 0.82f, sat = 0.55f, r, g, b, p = v * (1 - sat), qq = v * (1 - sat * f), tt = v * (1 - sat * q);
    switch (i) { case 0: r = v; g = tt; b = p; break; case 1: r = qq; g = v; b = p; break; case 2: r = p; g = v; b = tt; break;
                 case 3: r = p; g = qq; b = v; break; case 4: r = tt; g = p; b = v; break; default: r = v; g = p; b = qq; }
    *top = (Col){(uint8_t)(r * 255), (uint8_t)(g * 255), (uint8_t)(b * 255), 255};
    *bot = (Col){(uint8_t)(r * 200), (uint8_t)(g * 200), (uint8_t)(b * 200), 255};
}
static void draw_cell(Title *t, int x, int y, bool sel, bool focus, bool pressed) {
    if (sel) focus_ring(x, y, CW, CH, 16, focus ? C_FOCUS : (Col){72, 184, 236, 130});
    card(x, y, CW, CH, 16, pressed ? C_PRESS : C_CARDBG);
    // icono: el seleccionado crece un poco; sombra suave debajo para darle relieve
    int is = sel ? 120 : 112, ix = x + (CW - is) / 2, iy = y + 8 - (sel ? 2 : 0);
    rrect(ix - 1, iy + 5, is + 2, is, 14, (Col){10, 50, 80, sel ? 44 : 28});
    rrect(ix, iy + 3, is, is, 13, (Col){10, 50, 80, sel ? 36 : 20});
    if (t->tex) { SDL_Rect d = {ix, iy, is, is}; SDL_RenderCopy(R, t->tex, NULL, &d); }
    else {
        Col a, b; game_tint(t->lo, &a, &b);
        rrect(ix, iy, is, is, 16, b); rrect(ix + 1, iy + 1, is - 2, is / 2, 15, a);
        rrect(ix + 8, iy + 5, is - 16, 6, 3, (Col){255, 255, 255, 60});
        char c[2] = {t->name[0] ? t->name[0] : '?', 0}; if (c[0] >= 'a' && c[0] <= 'z') c[0] -= 32;
        txt(F_L, c, x + CW / 2, iy + is / 2 - 22, C_WHITE, 1);
    }
    if (t->usb) tag_pill(x + 6, y + 6, "USB", (Col){70, 200, 238, 255}, (Col){0, 140, 190, 255});
    else tag_pill(x + 6, y + 6, "MLC", (Col){150, 166, 182, 255}, (Col){104, 122, 140, 255});
    if (t->upd || t->dlc) tag_plus(x + CW - 22, y + 22);
    tblock(t->name, x + 8, y + 126, CW - 16, 56, 18, 11, true, sel && focus ? C_ACC : C_TXT, 1, 1);   // titulo COMPLETO y en negrita, centrado bajo el icono
}
static void draw_main(void) {
    header("UTools", "", false);
    float tgt = g_panel ? 1.0f : 0.0f; g_pv += (tgt - g_pv) * 0.28f; if (fabsf(tgt - g_pv) < 0.01f) g_pv = tgt;
    int px = 24 - (int)((1.0f - g_pv) * (PW + 40)), left = 24 + (int)(g_pv * (PW + 24)), cw = W - 24 - left;

    // --- panel izquierdo ---
    if (g_pv > 0.02f) {
        card(px, 118, PW, 482, 22, C_CARDBG);
        txt(F_XS, "MENU", px + 22, 132, C_DIM, 0);
        for (int i = 0; i < 9; i++) {
            int y = 154 + i * 44, ix = px + 12, iw = PW - 24, rh = 40; bool s = g_focus == 1 && i == g_psel, pr = t_down(ix, y, iw, rh), isl = (i == 5);
            card(ix, y, iw, rh, 15, s ? C_FOCUS : (pr ? C_PRESS : C_CARDBG));
            if (s) { rrect(ix + 3, y + 3, iw - 6, rh - 6, 12, C_WHITE); rrect(ix + 4, y + 4, iw - 8, rh - 8, 11, C_SEL); }
            Col bgc = s ? (Col){0, 125, 165, 255} : C_ICBG;
            rrect(ix + 8, y + 5, 30, 30, 10, bgc); ico(PIC[i], ix + 23, y + 20, s ? C_WHITE : C_ACC, bgc);
            int tw2 = iw - 54 - (isl ? 92 : 8);
            if (isl) tblock(PI[i], ix + 48, y, tw2, rh, 20, 12, false, s ? C_WHITE : C_TXT, 0, 1);
            else {
                tblock(PI[i], ix + 48, y + 1, tw2, 22, 20, 12, false, s ? C_WHITE : C_TXT, 0, 0);
                tblock(i == 4 ? (g_dark ? TR("Activado") : TR("Desactivado")) : PD[i], ix + 48, y + 20, tw2, 18, 16, 10, false, s ? C_SELDIM : C_DIM, 0, 0);
            }
            int r = isl ? seg2(ix + iw - 88, y + 5, 80, 30, "ES", "EN", g_lang, true) : -1;   // interruptor de idioma
            if (r >= 0) { g_psel = i; g_focus = 1; if (r != g_lang) set_lang(r); }
            else if (t_tap(ix, y, iw, rh)) { g_psel = i; g_focus = 1; vk(K_A); }
        }
        if (button(px + 14, 552, PW - 28, 38, TR("Ocultar panel"), BS_SEC, true, false, 0)) vk(K_Y);
    } else {
        card(-14, 318, 52, 90, 18, C_CARDBG); chevron_r(14, 363, 8, 4, C_ACC);
        if (t_tap(0, 290, 64, 150)) vk(K_Y);
    }

    // --- almacenamiento ---
    int sw = 236, sx = left + (cw - 3 * sw - 32) / 2;
    draw_storage_card(sx, 114, sw, TR("Disco duro"), sys.usb ? "WFS" : "", sys.usb);
    draw_storage_card(sx + sw + 16, 114, sw, TR("Tarjeta SD"), sys.mode == 2 ? TR("emulada") : (sys.mode == 1 ? TR("fisica") : ""), sys.sd);
    draw_storage_card(sx + 2 * (sw + 16), 114, sw, TR("Memoria interna"), "MLC", sys.mlc);

    // --- juegos ---
    { char jt[64]; if (nT) snprintf(jt, sizeof jt, TR("JUEGOS INSTALADOS  (%d)"), nT); else snprintf(jt, sizeof jt, TR("JUEGOS INSTALADOS")); txt(F_XS, jt, left + 4, 204, C_DIM, 0); }
    if (nT && scan_state != 1) txt(F_XS, TR("Toca un juego para ver sus opciones"), left + cw - 4, 204, C_DIM, 2);
    int cols = grid_cols(), gw = cols * CW + (cols - 1) * GAP, gx = left + (cw - gw) / 2, gy = 236;
    if (nT == 0) {
        card(left, gy + 50, cw, 150, 22, C_CARDBG);
        if (scan_state == 1) { txt(F_M, TR("Leyendo juegos instalados..."), left + cw / 2, gy + 80, C_TXT, 1); bar(left + cw / 2 - 250, gy + 138, 500, 18, 0.5, C_ACC, C_ACC2, true); }
        else if (!sys.mocha) tblock(TR("Requiere Aroma con Mocha: no se detecto acceso al sistema"), left + 24, gy + 60, cw - 48, 90, 28, 14, false, C_WARN, 1, 1);
        else txt(F_M, TR("No se encontraron juegos instalados."), left + cw / 2, gy + 100, C_DIM, 1);
    } else {
        int rows = (nT + cols - 1) / cols, maxtop = rows > ROWS ? rows - ROWS : 0;
        int ds = t_drag_steps(left, gy, cw, ROWS * (CH + GAP) + 12, CH + GAP);
        if (ds) {
            g_top = clampi(g_top + ds, 0, maxtop);
            int sr = g_sel / cols; if (sr < g_top) g_sel += (g_top - sr) * cols; else if (sr >= g_top + ROWS) g_sel -= (sr - (g_top + ROWS - 1)) * cols;
            g_sel = clampi(g_sel, 0, nT - 1);
        }
        if (g_top > maxtop) g_top = maxtop; if (g_top < 0) g_top = 0;
        int first = g_top * cols, last = (g_top + ROWS) * cols; if (last > nT) last = nT;
        int loads = 0;   // iconos: se cargan pocos por fotograma y se liberan los que quedan lejos
        for (int i = 0; i < nT; i++) if (T[i].tex && (i < first - 2 * cols || i >= last + 2 * cols)) { SDL_DestroyTexture(T[i].tex); T[i].tex = NULL; T[i].tried = false; }
        for (int i = first; i < last; i++) if (!T[i].tried && loads < 3) { load_icon_tex(&T[i]); loads++; }
        for (int i = first; i < last; i++) {
            int r = i / cols - g_top, c = i % cols, cx = gx + c * (CW + GAP), cy = gy + 6 + r * (CH + GAP);
            draw_cell(&T[i], cx, cy, i == g_sel, g_focus == 0, t_down(cx, cy, CW, CH));
            if (scan_state != 1 && t_tap(cx, cy, CW, CH)) { g_sel = i; g_focus = 0; vk(K_A); }
        }
        scrollbar(W - 16, gy + 6, ROWS * CH + GAP, rows, ROWS, g_top);
    }
}

#ifdef UTOOLS_PREVIEW
#include "preview_hook.h"
#endif

#include "explorer.h"
#include "botw.h"

int main(void) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) SDL_Init(SDL_INIT_VIDEO);
    TTF_Init(); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    SDL_Window *win = SDL_CreateWindow("UTools", 0, 0, W, H, 0);
#ifdef UTOOLS_PREVIEW
    R = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
#else
    R = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
#endif
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); SDL_RenderSetLogicalSize(R, W, H);
    { SDL_RWops *lr = SDL_RWFromConstMem(LOGO_PNG, (int)LOGO_PNG_LEN); SDL_Surface *ls = lr ? IMG_Load_RW(lr, 1) : NULL;
      if (ls) { g_logo = SDL_CreateTextureFromSurface(R, ls); SDL_FreeSurface(ls); if (g_logo) SDL_SetTextureBlendMode(g_logo, SDL_BLENDMODE_BLEND); } }
#ifdef UTOOLS_PREVIEW
    preview_fonts(&F_XS, &F_S, &F_M, &F_L, &F_XL);
#else
    void *fd = NULL; uint32_t fsz = 0; OSGetSharedData(OS_SHAREDDATATYPE_FONT_STANDARD, 0, &fd, &fsz);
    F_XS = TTF_OpenFontRW(SDL_RWFromConstMem(fd, fsz), 0, 19); F_S = TTF_OpenFontRW(SDL_RWFromConstMem(fd, fsz), 0, 22);
    F_M = TTF_OpenFontRW(SDL_RWFromConstMem(fd, fsz), 0, 28); F_L = TTF_OpenFontRW(SDL_RWFromConstMem(fd, fsz), 0, 36);
    F_XL = TTF_OpenFontRW(SDL_RWFromConstMem(fd, fsz), 0, 48); g_fd = fd; g_fsz = fsz;
    VPADInit(); KPADInit(); WPADEnableURCC(1);
#endif

    snd_init();
    lang_init(); load_lang(); busy(TR("Iniciando UTools...")); detect(); load_theme(); purge_logs(); wipe_old_exports();
    if (sys.mocha) start_scan();
    tgt_usb = sys.usb ? 1 : 0;

    bool run = true; uint32_t frame = 0; (void)frame;

    while (run) {
        SDL_Event ev; while (SDL_PollEvent(&ev)) if (ev.type == SDL_QUIT) run = false;
        uint32_t k = get_keys(); g_ui_on = true; g_vk = 0;
        if (scan_state == 2 && st == S_MENU) {            // lista de juegos lista: sustituir la anterior
            bool have = nT > 0 && g_sel < nT; int lo = have ? (int)T[g_sel].lo : 0;
            adopt_scan(lo, have, &g_sel);
        }
        switch (st) {
        case S_MENU: {
            draw_main();
            bool can_open = g_focus == 1 || (nT && scan_state != 1);
            FB fb[2] = {{g_focus == 0 ? TR("Opciones") : TR("Aceptar"), K_A, BS_PRI, can_open}, {g_panel ? TR("Ocultar panel") : TR("Mostrar panel"), K_Y, BS_SEC, true}};
            footer_bar(fb, 2, g_focus == 0 ? TR("Toca un juego o usa las flechas") : TR("Toca una opcion o usa las flechas"));
            k |= vk_take();
            int cols = grid_cols();
            if (k & K_Y) { g_panel = !g_panel; if (!g_panel) g_focus = 0; if (g_sel >= nT) g_sel = nT ? nT - 1 : 0; }
            if (g_focus == 0) {
                if (nT) {
                    if (k & K_LEFT) { if (g_sel % cols == 0) { if (g_panel) g_focus = 1; } else g_sel--; }
                    if (k & K_RIGHT) { if (g_sel % cols < cols - 1 && g_sel + 1 < nT) g_sel++; }
                    if (k & K_UP) { if (g_sel >= cols) g_sel -= cols; }
                    if (k & K_DOWN) { if (g_sel + cols < nT) g_sel += cols; else if (g_sel / cols < (nT - 1) / cols) g_sel = nT - 1; }
                    scroll(g_sel / cols, &g_top, ROWS);
                    if ((k & K_A) && scan_state != 1) { cur = &T[g_sel]; popt = 0; cur_bak = bak_exists(cur); saves_probe_start(cur->lo); st = S_GAME; }
                } else if ((k & K_LEFT) && g_panel) g_focus = 1;
            } else {
                if (k & K_UP) g_psel = sel_clamp(g_psel - 1, 9); if (k & K_DOWN) g_psel = sel_clamp(g_psel + 1, 9);
                if ((k & K_RIGHT) && nT) g_focus = 0;
                if (k & K_A) {
                    if (g_psel == 8) run = false;
                    else if (g_psel == 7) { exsel = extop = 0; st = S_EXTRAS; }
                    else if (g_psel == 6) st = S_TOOLS;
                    else if (g_psel == 5) set_lang(g_lang == LANG_EN ? LANG_ES : LANG_EN);
                    else if (g_psel == 4) { apply_theme(!g_dark); save_theme(); }
                    else if (!sys.mocha) { snprintf(msg, sizeof msg, TR("Esta funcion necesita Aroma + Mocha (Tiramisu/Stroopwafel).")); after = S_MENU; st = S_MSG; }
                    else if (g_psel == 0) { wopt = 0; st = S_WUPMENU; }
                    else if (g_psel == 1) {
                        if (scan_state) { snprintf(msg, sizeof msg, TR("Todavia se estan leyendo los juegos. Intenta de nuevo en unos segundos.")); after = S_MENU; st = S_MSG; }
                        else { busy(TR("Buscando partidas...")); scan_saves(); svsel = svtop = 0; st = S_SAVES; }
                    }
                    else if (g_psel == 3) { start_scan(); }
                    else if (g_psel == 2) {
                        if (scan_state) { snprintf(msg, sizeof msg, TR("Todavia se estan leyendo los juegos. Intenta de nuevo en unos segundos.")); after = S_MENU; st = S_MSG; }
                        else { busy(TR("Buscando partidas en la SD...")); scan_imports(); imsel = imtop = 0; st = S_IMPORT; }
                    }
                }
            }
        } break;

        case S_GAME: {   // opciones del juego, sobre la pantalla principal
            g_ui_on = false; draw_main(); g_ui_on = true;
            col((Col){10, 30, 50, 130}); SDL_Rect dim = {0, 0, W, H}; SDL_RenderFillRect(R, &dim);
            card(300, 84, 680, 524, 26, C_CARDBG);
            rrect(336, 112, 132, 132, 18, C_CARD2);
            if (cur->tex) { SDL_Rect d = {342, 118, 120, 120}; SDL_RenderCopy(R, cur->tex, NULL, &d); }
            tblock(cur->name, 490, 114, 460, 78, 28, 13, true, C_TXT, 0, 0);          // titulo completo y en negrita
            bool anysv = sp_has[0] || sp_has[1] || sp_has[2];
            char info[140]; snprintf(info, sizeof info, "%s%s%s%s", cur->usb ? TR("Disco duro") : TR("Memoria interna"), cur->upd ? "  +Update" : "", cur->dlc ? "  +DLC" : "", sp_state == 1 ? TR("  |  buscando partidas...") : (anysv ? TR("  |  con partidas") : ""));
            tblock(info, 490, 194, 460, 26, 19, 11, false, C_DIM, 0, 0);
            char id[40]; snprintf(id, sizeof id, "00050000-%08X", cur->lo); txt(F_XS, id, 490, 222, C_DIM, 0);
            enum { G_ICON, G_REST, G_UNI, G_CANCEL };
            static const char *gl[4] = {"Cambiar icono", "Restaurar icono original", "Desinstalar juego", "Cancelar"};
            static const char *gd[4] = {"Elige una imagen de sd:/iconos", "Vuelve al icono original del juego", "Borra el juego del disco (pide confirmacion)", "Cerrar este menu"};
            static const int gi[4] = {18, 3, 12, 14}, gs[4] = {0, 0, 1, 2};
            int go[4], ng = 0; go[ng++] = G_ICON; if (cur_bak) go[ng++] = G_REST; go[ng++] = G_UNI; go[ng++] = G_CANCEL;
            if (popt >= ng) popt = 0;
            for (int i = 0; i < ng; i++) if (opt_row(330, 278 + i * 78, 620, 72, gi[go[i]], gl[go[i]], gd[go[i]], i == popt, gs[go[i]])) { popt = i; vk(K_A); }
            if (t_tap_out(300, 84, 680, 524)) vk(K_B);
            FB fb[2] = {{TR("Cancelar"), K_B, BS_SEC, true}, {TR("Aceptar"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, TR("Toca una opcion, o fuera del recuadro para volver"));
            k |= vk_take();
            if (k & K_UP) popt = sel_clamp(popt - 1, ng); if (k & K_DOWN) popt = sel_clamp(popt + 1, ng);
            if (k & K_B) st = S_MENU;
            if (k & K_A) {
                int o = go[popt];
                if (o == G_CANCEL) st = S_MENU;
                else if (o == G_UNI) { saveopt = 0; st = S_SAVEQ; }
                else if (o == G_ICON) { busy(TR("Leyendo iconos de sd:/iconos...")); icon_open(cur); st = S_ICON; }
                else { busy(TR("Restaurando icono...")); restore_icon(cur, msg, sizeof msg); cur_bak = bak_exists(cur); after = S_GAME; st = S_MSG; }
            }
        } break;

        case S_ICON: {   // elegir una imagen de sd:/iconos para usarla como icono del juego
            header(TR("Cambiar icono"), cur->name, true);
            if (ic_tex_idx != isel) ic_load_prev();
            card(140, 116, 1000, 100, 20, C_CARDBG);
            char b[200]; snprintf(b, sizeof b, TR("Tamano del icono de este juego: %d x %d px"), ic_dw, ic_dh);
            txt(F_M, b, 172, 124, C_TXT, 0);
            tblock(TR("Formatos: PNG, JPG, BMP o TGA (PNG/TGA conservan la transparencia). Se convierte solo a TGA de 32 bits."), 172, 160, 840, 24, 19, 11, false, C_DIM, 0, 0);
            tblock(TR("Si la imagen tiene otro tamano se ajusta sola (sin deformarla). Mejor usar exactamente ese tamano."), 172, 184, 840, 24, 19, 11, false, C_DIM, 0, 0);
            rrect(1036, 124, 84, 84, 14, C_CARD2);
            if (ic_tex) { SDL_Rect d = {1038, 126, 80, 80}; SDL_RenderCopy(R, ic_tex, NULL, &d); }
            list_drag(140, 232, 1000, IVIS * LROW, nIF, IVIS, &itop, &isel);
            if (!nIF) {
                card(160, 250, 960, 230, 22, C_CARDBG);
                txt(F_M, TR("No hay imagenes en sd:/iconos"), W / 2, 282, C_TXT, 1);
                snprintf(b, sizeof b, TR("Copia tus imagenes (de %d x %d px) a la carpeta iconos de la raiz de la SD."), ic_dw, ic_dh);
                txt(F_S, b, W / 2, 346, C_DIM, 1); txt(F_S, TR("Despues pulsa Actualizar."), W / 2, 384, C_DIM, 1);
            }
            for (int i = itop; i < nIF && i < itop + IVIS; i++) {
                int y = 232 + (i - itop) * LROW; bool sl = i == isel; char rt[100]; Col rc;
                if (row_card(140, y, 1000, 60, sl)) isel = i;
                tblock(IFL[i].name, 172, y + 2, 520, 56, 28, 12, false, sl ? C_WHITE : C_TXT, 0, 1);
                if (IFL[i].w <= 0) { snprintf(rt, sizeof rt, TR("tamano desconocido")); rc = sl ? C_WHITE : C_DIM; }
                else if (IFL[i].w == ic_dw && IFL[i].h == ic_dh) { snprintf(rt, sizeof rt, TR("%d x %d  -  tamano exacto"), IFL[i].w, IFL[i].h); rc = sl ? C_WHITE : C_OK; }
                else { snprintf(rt, sizeof rt, TR("%d x %d  -  se ajustara a %d x %d"), IFL[i].w, IFL[i].h, ic_dw, ic_dh); rc = sl ? C_WHITE : C_WARN; }
                tblock(rt, 708, y + 2, 400, 56, 22, 12, false, rc, 2, 1);
            }
            scrollbar(W - 40, 232, IVIS * LROW - 10, nIF, IVIS, itop);
            FB fb[3] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Actualizar"), K_X, BS_SEC, true}, {TR("Usar este icono"), K_A, BS_PRI, nIF > 0}};
            footer_bar(fb, 3, TR("Toca una imagen para seleccionarla"));
            k |= vk_take();
            if (k & K_UP) isel = sel_clamp(isel - 1, nIF); if (k & K_DOWN) isel = sel_clamp(isel + 1, nIF);
            scroll(isel, &itop, IVIS);
            if (k & K_X) { scan_icons(); isel = itop = 0; ic_free_prev(); }
            if (k & K_B) { ic_free_prev(); st = S_GAME; }
            if ((k & K_A) && nIF) {
                char fp[220]; snprintf(fp, sizeof fp, "%s/%s", ICONDIR, IFL[isel].name);
                busy(TR("Aplicando icono...")); apply_icon(cur, fp, msg, sizeof msg);
                ic_free_prev(); cur_bak = bak_exists(cur); after = S_GAME; st = S_MSG;
            }
        } break;

        case S_SAVEQ: {
            header(TR("Desinstalar juego"), cur->name, true);
            card(190, 140, 900, 400, 26, C_CARDBG);
            txt(F_L, TR("Que hacer con las partidas guardadas?"), W / 2, 160, C_TXT, 1);
            { char sv[160];   // la busqueda corre en segundo plano (se lanzo al abrir el juego)
              if (sp_state == 1) snprintf(sv, sizeof sv, TR("Buscando partidas en segundo plano..."));
              else if (sp_has[0] || sp_has[1] || sp_has[2]) snprintf(sv, sizeof sv, TR("Partidas encontradas en: %s%s%s%s%s"), sp_has[0] ? TR("memoria interna") : "", sp_has[0] && sp_has[1] ? ", " : "", sp_has[1] ? TR("disco WFS") : "", (sp_has[0] || sp_has[1]) && sp_has[2] ? ", " : "", sp_has[2] ? "SD" : "");
              else snprintf(sv, sizeof sv, TR("No se encontraron partidas guardadas de este juego"));
              tblock(sv, 240, 204, 800, 32, 22, 13, false, C_DIM, 1, 1); }
            const char *o[3] = {TR("Desinstalar y CONSERVAR las partidas"), TR("Desinstalar y BORRAR las partidas"), TR("Cancelar")};
            int sty[3] = {BS_PRI, BS_DANGER, BS_SEC};
            const char *dd[3] = {TR("Las partidas guardadas se mantienen"), TR("Se eliminan tambien las partidas del juego"), TR("Volver sin desinstalar")};
            const char *ot[3] = {TR("Desinstalar y conservar partidas"), TR("Desinstalar y borrar partidas"), TR("Cancelar")};
            const int ic[3] = {13, 12, 14}; const int st3[3] = {0, 1, 2}; (void)sty; (void)o;
            for (int i = 0; i < 3; i++) if (opt_row(240, 248 + i * 94, 800, 84, ic[i], ot[i], dd[i], i == saveopt, st3[i])) { saveopt = i; vk(K_A); }
            FB fb[2] = {{TR("Cancelar"), K_B, BS_SEC, true}, {TR("Aceptar"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, TR("Elige que hacer con las partidas guardadas"));
            k |= vk_take();
            if (k & K_UP) saveopt = (saveopt + 2) % 3; if (k & K_DOWN) saveopt = (saveopt + 1) % 3;
            if (k & K_B) st = S_GAME;
            if (k & K_A) {
                if (saveopt == 2) st = S_GAME;
                else {   // se desinstala (y se buscan/borran las partidas) en un hilo aparte; la pantalla sigue viva
                    g_uj.t = *cur; g_uj.delsave = saveopt == 1; g_uj.msg[0] = 0; ustat(TR("Preparando...")); g_uj.state = 1;
                    SDL_Thread *th = SDL_CreateThread(uninst_thread, "desinstalar", NULL);
                    if (th) { SDL_DetachThread(th); st = S_UNINST; }
                    else { uninst_thread(NULL); snprintf(msg, sizeof msg, "%s", g_uj.msg); cur = NULL; start_scan(); after = S_MENU; st = S_MSG; }
                }
            }
        } break;

        case S_WUPMENU: {
            header(TR("Instalar WUP"), TR("Elige desde donde instalar"), true);
            const char *o[2] = {TR("Instalar desde SD"), TR("Instalar desde EXFAT")};
            const char *d[2] = {TR("Carpetas en sd:/install"), TR("Memoria o disco USB en formato exFAT")};
            const int ic[2] = {10, 1};
            for (int i = 0; i < 2; i++)
                if (opt_row(190, 170 + i * 134, 900, 110, ic[i], o[i], d[i], i == wopt, 0)) { wopt = i; vk(K_A); }
            FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Aceptar"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, TR("Toca una opcion o usa las flechas"));
            k |= vk_take();
            if (k & (K_UP | K_DOWN)) wopt = !wopt;
            if (k & K_B) st = S_MENU;
            else if (k & K_A) {
                if (wopt == 0) { scan_wup(); st = S_INSTALL; wsel = 0; wtop = 0; }
                else { busy(TR("Buscando USB exFAT...")); usb_scan(true); usel = 0; utop = 0; show_diag = false; st = S_USB; }
            }
        } break;

        case S_SAVES: {   // marcar juegos
            int nm = marked_count(); char sub[120];
            snprintf(sub, sizeof sub, TR("Juegos del disco duro   |   Marcados: %d de %d"), nm, nSV);
            header(TR("Exportar Partidas"), sub, true);
            list_drag(140, 116, 1000, EVIS * 92, nSV, EVIS, &svtop, &svsel);
            if (!nSV) { card(160, 220, 960, 140, 22, C_CARDBG); tblock(sys.usb ? TR("No hay juegos del disco duro con partidas guardadas") : TR("No se detecta el disco duro"), 190, 240, 900, 100, 28, 14, false, C_DIM, 1, 1); }
            int loads = 0;
            for (int i = svtop; i < nSV && i < svtop + EVIS; i++) {
                int y = 120 + (i - svtop) * 92; bool s = i == svsel; Exp *x = &EX[i]; Title *t = &T[x->t];
                if (row_card(140, y, 1000, 82, s)) { svsel = i; x->marked = !x->marked; }
                rrect(164, y + 25, 32, 32, 8, s ? C_WHITE : C_DIM); rrect(167, y + 28, 26, 26, 6, x->marked ? C_OK : C_CARDBG);
                if (x->marked) { tline(172, y + 41, 177, y + 47, 4, C_WHITE); tline(177, y + 47, 188, y + 34, 4, C_WHITE); }
                if (!t->tried && loads < 2) { load_icon_tex(t); loads++; }
                rrect(214, y + 9, 64, 64, 10, C_CARD2);
                if (t->tex) { SDL_Rect d = {214, y + 9, 64, 64}; SDL_RenderCopy(R, t->tex, NULL, &d); }
                tblock(t->name, 296, y + 8, 820, 36, 28, 13, true, s ? C_WHITE : C_TXT, 0, 1);
                char info[160], sz[32]; fmt_size(x->size, sz, sizeof sz);
                snprintf(info, sizeof info, TR("Usuarios: %d%s   |   %s%s   |   Copias: %d"), x->na, x->common ? TR(" + datos comunes") : "", sz, x->mlc ? TR("  (en MLC)") : "", x->copies);
                tblock(info, 296, y + 46, 820, 28, 22, 12, false, s ? C_SELDIM : C_DIM, 0, 1);
            }
            scrollbar(W - 40, 120, EVIS * 92 - 10, nSV, EVIS, svtop);
            FB fb[4] = {{TR("Volver"), K_B, BS_SEC, true}, {nm == nSV && nSV ? TR("Ninguno") : TR("Todos"), K_X, BS_SEC, nSV > 0}, {TR("Marcar"), K_A, BS_SEC, nSV > 0}, {TR("Exportar"), K_PLUS, BS_PRI, nSV > 0}};
            footer_bar(fb, 4, TR("Toca para marcar"));
            k |= vk_take();
            if (k & K_UP) svsel = sel_clamp(svsel - 1, nSV); if (k & K_DOWN) svsel = sel_clamp(svsel + 1, nSV);
            scroll(svsel, &svtop, EVIS);
            if (k & K_B) st = S_MENU;
            else if (nSV) {
                if (k & K_A) EX[svsel].marked = !EX[svsel].marked;
                if (k & K_X) { bool all = marked_count() != nSV; for (int i = 0; i < nSV; i++) EX[i].marked = all; }
                if (k & K_PLUS) {
                    if (!marked_count()) EX[svsel].marked = true;       // sin marcas: el juego resaltado
                    busy(TR("Leyendo usuarios...")); collect_accounts(); st = S_EXPWHO;
                }
            }
        } break;

        case S_EXPWHO: {   // que exportar
            char sub[80]; snprintf(sub, sizeof sub, TR("Juegos marcados: %d"), marked_count());
            header(TR("Que quieres exportar?"), sub, true);
            int n = 1 + nACC + (who_common ? 1 : 0);
            list_drag(140, 116, 1000, LVIS * LROW, n, LVIS, &whotop, &whosel);
            for (int i = whotop; i < n && i < whotop + LVIS; i++) {
                int y = 120 + (i - whotop) * LROW; bool s = i == whosel; char l[100];
                if (i == 0) snprintf(l, sizeof l, TR("Todo (todos los usuarios y datos comunes)"));
                else if (i <= nACC && (!strncmp(ACC[i - 1].name, "Usuario ", 8) || !strncmp(ACC[i - 1].name, "User ", 5))) snprintf(l, sizeof l, TR("Solo %s y datos comunes"), ACC[i - 1].name);
                else if (i <= nACC) snprintf(l, sizeof l, TR("Solo %s (%s) y datos comunes"), ACC[i - 1].name, ACC[i - 1].id);
                else snprintf(l, sizeof l, TR("Solo datos comunes"));
                if (row_card(140, y, 1000, 60, s)) { whosel = i; vk(K_A); }
                tblock(l, 172, y + 2, 940, 56, 28, 12, false, s ? C_WHITE : C_TXT, 0, 1);
            }
            scrollbar(W - 40, 120, LVIS * LROW - 10, n, LVIS, whotop);
            FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Exportar"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, TR("Se crea una copia nueva; no se sobrescribe ninguna"));
            k |= vk_take();
            if (k & K_UP) whosel = sel_clamp(whosel - 1, n); if (k & K_DOWN) whosel = sel_clamp(whosel + 1, n);
            scroll(whosel, &whotop, LVIS);
            if (k & K_B) st = S_SAVES;
            else if (k & K_A) { export_saves(whosel, msg, sizeof msg); after = S_MENU; st = S_MSG; }
        } break;

        case S_IMPORT: {
            header(TR("Importar Partida"), TR("Copias en sd:/wiiu/apps/Utools/Save"), true);
            list_drag(140, 116, 1000, LVIS * LROW, nIM, LVIS, &imtop, &imsel);
            if (!nIM) { card(160, 220, 960, 140, 22, C_CARDBG); tblock(TR("No hay partidas en la carpeta Save. Primero usa Exportar Partidas."), 190, 240, 900, 100, 28, 14, false, C_DIM, 1, 1); }
            for (int i = imtop; i < nIM && i < imtop + LVIS; i++) {
                int y = 118 + (i - imtop) * LROW; bool s = i == imsel, ok = IM[i].game >= 0;
                if (row_card(140, y, 1000, 60, s)) imsel = i;
                tblock(IM[i].label, 172, y + 2, 620, 30, 24, 12, false, s ? C_WHITE : C_TXT, 0, 1);
                tblock(IM[i].info, 172, y + 33, 620, 24, 19, 11, false, s ? C_SELDIM : C_DIM, 0, 1);
                tblock(ok ? TR("Lista para importar") : TR("Juego no instalado"), 808, y + 2, 300, 56, 22, 12, false, s ? C_WHITE : (ok ? C_OK : C_DIM), 2, 1);
            }
            scrollbar(W - 40, 118, LVIS * LROW - 10, nIM, LVIS, imtop);
            bool can = nIM && IM[imsel].game >= 0;
            FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Importar"), K_A, BS_PRI, can}};
            footer_bar(fb, 2, TR("Toca una copia para seleccionarla"));
            k |= vk_take();
            if (k & K_UP) imsel = sel_clamp(imsel - 1, nIM); if (k & K_DOWN) imsel = sel_clamp(imsel + 1, nIM);
            scroll(imsel, &imtop, LVIS);
            if (k & K_B) st = S_MENU;
            else if ((k & K_A) && nIM && IM[imsel].game >= 0) { impopt = 1; st = S_IMPQ; }
        } break;

        case S_IMPQ: {   // confirmar (por defecto: Cancelar)
            header(TR("Importar Partida"), IM[imsel].label, true);
            card(190, 150, 900, 380, 26, C_CARDBG);
            tblock(TR("Se reemplazara la partida actual del juego. Antes se guardara un respaldo en la carpeta Save. El juego debe estar cerrado."), 240, 176, 800, 110, 28, 14, false, C_TXT, 1, 1);
            if (opt_row(240, 296, 800, 90, 7, TR("Importar"), TR("Reemplaza la partida actual (se hace un respaldo)"), impopt == 0, 1)) { impopt = 0; vk(K_A); }
            if (opt_row(240, 402, 800, 90, 14, TR("Cancelar"), TR("Volver sin cambios"), impopt == 1, 2)) { impopt = 1; vk(K_A); }
            FB fb[2] = {{TR("Cancelar"), K_B, BS_SEC, true}, {TR("Aceptar"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, "");
            k |= vk_take();
            if (k & (K_UP | K_DOWN)) impopt = !impopt;
            if (k & K_B) st = S_IMPORT;
            else if (k & K_A) {
                if (impopt == 1) st = S_IMPORT;
                else { import_save(&IM[imsel], msg, sizeof msg); scan_imports(); imsel = imtop = 0; after = S_IMPORT; st = S_MSG; }
            }
        } break;

        case S_EXTRAS: extras_frame(k); break;
        case S_BOTW_SEL: bw_sel_frame(k); break;
        case S_BOTW_ED: bw_ed_frame(k); break;
        case S_BOTW_VAL: bw_val_frame(k); break;
        case S_BOTW_QUICK: bw_quick_frame(k); break;
        case S_BOTW_ADD: bw_add_frame(k); break;
        case S_BOTW_SAVEQ: bw_saveq_frame(k); break;
        case S_TOOLS: {
            static int topt;
            header(TR("Herramientas"), TR("Utilidades para tu consola"), true);
            const char *o[4] = {TR("Probar mandos"), TR("Explorador de archivos"), TR("Test de disco (SD y HDD)"), TR("Test de Internet")};
            const char *d[4] = {TR("GamePad, Mando Pro, Wii Remote y mas"), TR("Copiar, mover y borrar en la SD o un USB exFAT"), TR("Mide la lectura y escritura de la SD y el disco duro"), TR("Mide ping, velocidad de descarga y de subida")};
            const int ic[4] = {8, 11, 17, 19};
            for (int i = 0; i < 4; i++)
                if (opt_row(190, 118 + i * 118, 900, 104, ic[i], o[i], d[i], i == topt, 0)) { topt = i; vk(K_A); }
            FB fb[2] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Abrir"), K_A, BS_PRI, true}};
            footer_bar(fb, 2, "");
            k |= vk_take();
            if (k & K_UP) topt = (topt + 3) % 4; if (k & K_DOWN) topt = (topt + 1) % 4;
            if (k & K_B) st = S_MENU;
            else if (k & K_A) {
                if (topt == 1) { xopen_explorer(); st = S_EXPLORER; }
                else if (topt == 2) { for (int i = 0; i < 2; i++) { BN.w[i] = BN.r[i] = -1; BN.note[i][0] = 0; } BN.cur = BN.total = BN.phase = 0; bench_info(); st = S_BENCH; }
                else if (topt == 3) { if (!NT.run) memset((void *)&NT, 0, sizeof NT); st = S_NET; }
                else { pt_reset(); st = S_PADTEST; }
            }
        } break;

        case S_BENCH: {
            header(TR("Test de disco"), TR("Lectura y escritura secuencial (bloques de 1 MB)"), true);
            double mx = 40; for (int d = 0; d < 2; d++) { if (BN.w[d] > mx) mx = BN.w[d]; if (BN.r[d] > mx) mx = BN.r[d]; }
            for (int d = 0; d < 2; d++) {
                int y = 112 + d * 246; bool avail = d == 0 ? sys.sd : sys.usb, act = BN.run && BN.dev == d;
                card(140, y, 1000, 232, 24, C_CARDBG);
                ico(d == 0 ? 10 : 1, 200, y + 40, C_ACC, C_CARDBG);
                txt(F_M, d == 0 ? TR("Tarjeta SD") : TR("Disco duro (USB)"), 246, y + 20, C_TXT, 0);
                txt(F_XS, BN.freeinfo[d], 1100, y + 28, C_DIM, 2);
                if (!avail) { tblock(d == 0 ? TR("No se detecta la tarjeta SD") : TR("No se detecta el disco duro WFS"), 190, y + 90, 900, 80, 28, 14, false, C_WARN, 1, 1); continue; }
                for (int m = 0; m < 2; m++) {
                    int ry = y + 84 + m * 62; double v = m ? BN.r[d] : BN.w[d]; bool live = act && BN.phase == (m ? 2 : 1);
                    char val[48] = "-"; double frac = 0;
                    if (live) {
                        double el = bench_secs(BN.t0); frac = BN.total ? (double)BN.cur / (double)BN.total : 0;
                        if (el > 0.2) snprintf(val, sizeof val, "%.1f MB/s", (double)BN.cur / 1048576.0 / el); else snprintf(val, sizeof val, "...");
                    } else if (v >= 0) { frac = v / mx; snprintf(val, sizeof val, "%.1f MB/s", v); }
                    txt(F_XS, m ? TR("LECTURA") : TR("ESCRITURA"), 190, ry + 6, C_DIM, 0);
                    bar(340, ry + 4, 560, 26, frac, C_ACC, C_ACC2, live);
                    txt(F_M, val, 1090, ry, live ? C_ACC : C_TXT, 2);
                }
                if (BN.note[d][0]) txt(F_XS, BN.note[d], 190, y + 206, C_WARN, 0);
            }
            FB fb[3];
            char szl[40]; snprintf(szl, sizeof szl, TR("Tamano: %d MB"), BN_SZ[bn_szi]);
            fb[0] = (FB){BN.run ? TR("Cancelar") : TR("Volver"), K_B, BS_SEC, true};
            fb[1] = (FB){szl, K_Y, BS_SEC, !BN.run};
            fb[2] = (FB){BN.run ? TR("Midiendo...") : (BN.w[0] >= 0 || BN.w[1] >= 0 ? TR("Repetir") : TR("Iniciar")), K_A, BS_PRI, !BN.run};
            footer_bar(fb, 3, TR("Se crea un archivo temporal y se borra al terminar"));
            k |= vk_take();
            if (k & K_B) { if (BN.run) BN.cancel = 1; else st = S_TOOLS; }
            else if (!BN.run && (k & K_Y)) bn_szi = (bn_szi + 1) % 4;
            else if (!BN.run && (k & K_A)) bench_start();
        } break;

        case S_NET: {
            header(TR("Test de Internet"), TR("Ping, descarga y subida reales (HTTP, varias conexiones)"), true);
            net_draw();
            bool done = !NT.run && (NT.ping_state != NTS_PEND || NT.d[0].state != NTS_PEND);
            FB fb[3]; char szl[40], hint[120];
            snprintf(szl, sizeof szl, TR("Datos: %d MB"), NT_SZ[nt_szi]);
            if (NT.run && NT.cancel) snprintf(hint, sizeof hint, TR("Cancelando..."));
            else snprintf(hint, sizeof hint, TR("Usa hasta %d MB de datos de Internet (bajada + subida)"), NT_SZ[nt_szi] * 2);
            fb[0] = (FB){NT.run ? TR("Cancelar") : TR("Volver"), K_B, BS_SEC, !(NT.run && NT.cancel)};
            fb[1] = (FB){szl, K_Y, BS_SEC, !NT.run};
            fb[2] = (FB){NT.run ? TR("Midiendo...") : (done ? TR("Repetir") : TR("Iniciar")), K_A, BS_PRI, !NT.run};
            footer_bar(fb, 3, hint);
            k |= vk_take();
            if (k & K_B) { if (NT.run) NT.cancel = 1; else st = S_TOOLS; }
            else if (!NT.run && (k & K_Y)) nt_szi = (nt_szi + 1) % 4;
            else if (!NT.run && (k & K_A)) nettest_start(NT_SZ[nt_szi]);
        } break;

        case S_FTPSRV: {
            header(TR("Servidor FTP"), FS.run ? TR("Activo: conectate desde otro equipo") : TR("Comparte la SD y el USB por la red"), true);
            ftpsrv_draw();
            FB fb[4]; int nf = 0; char l1[40], l2[40];
            snprintf(l1, sizeof l1, TR("Solo lectura: %s"), fs_ro ? TR("Si") : "No"); snprintf(l2, sizeof l2, TR("Contrasena: %s"), fs_pass ? TR("Si") : "No");
            fb[nf++] = (FB){FS.run ? TR("Detener y volver") : TR("Volver"), K_B, BS_SEC, true};
            if (!FS.run) { fb[nf++] = (FB){l1, K_X, BS_SEC, true}; fb[nf++] = (FB){l2, K_Y, BS_SEC, true}; }
            fb[nf++] = (FB){FS.run ? TR("Detener") : TR("Iniciar"), K_A, BS_PRI, true};
            footer_bar(fb, nf, "");
            k |= vk_take();
            if (k & K_B) { ftps_stop(); xopen_explorer(); st = S_EXPLORER; }
            else if (!FS.run && (k & K_X)) fs_ro = !fs_ro;
            else if (!FS.run && (k & K_Y)) fs_pass = !fs_pass;
            else if (k & K_A) {
                if (FS.run) ftps_stop();
                else { busy(TR("Iniciando el servidor...")); fs_err[0] = 0; vf_init(g_fsa); ftps_start(21, fs_pass, fs_ro, fs_err, sizeof fs_err); }
            }
        } break;
        case S_EXPLORER: if (explorer_frame(k)) { if (xwant_srv) { xwant_srv = false; fs_err[0] = 0; st = S_FTPSRV; } else st = S_TOOLS; } break;

        case S_PADTEST: {   // aqui A, B, etc. no navegan: solo se prueban
            header(TR("Probar mandos"), TR("Pulsa cada boton y mueve los sticks"), true);
            bool out = pad_test_screen();
            if (out || (vk_take() & K_B)) st = S_TOOLS;
        } break;

        case S_INSTALL: {
            header(TR("Instalar desde SD"), TR("Carpetas en sd:/install  (cada una con title.tmd, title.tik y archivos .app)"), true);
            list_drag(140, 116, 1000, LVIS * LROW, nW, LVIS, &wtop, &wsel);
            if (!nW) { card(160, 220, 960, 120, 22, C_CARDBG); txt(F_M, TR("No hay carpetas en sd:/install"), W / 2, 262, C_DIM, 1); }
            for (int i = wtop; i < nW && i < wtop + LVIS; i++) {
                int y = 118 + (i - wtop) * LROW; bool s = i == wsel;
                if (row_card(140, y, 1000, 60, s)) wsel = i;
                tblock(WP[i].name, 172, y + 2, 540, 56, 28, 12, false, s ? C_WHITE : C_TXT, 0, 1);
                tblock(WP[i].valid ? TR("Valido") : TR("Incompleto (falta tmd / tik / app)"), 730, y + 2, 378, 56, 22, 12, false, s ? C_WHITE : (WP[i].valid ? C_OK : C_BAD), 2, 1);
            }
            scrollbar(W - 40, 118, LVIS * LROW - 10, nW, LVIS, wtop);
            txt(F_S, TR("Destino"), 160, 566, C_DIM, 0);
            { int r = seg2(260, 554, 520, 48, TR("Disco duro (WFS)"), TR("Memoria interna"), tgt_usb && sys.usb ? 0 : 1, sys.usb); if (r >= 0) tgt_usb = !r; }
            if (!sys.usb) tblock(TR("No hay disco USB formateado para Wii U"), 800, 556, 330, 44, 19, 11, false, C_WARN, 0, 1);
            FB fb[3] = {{TR("Volver"), K_B, BS_SEC, true}, {TR("Cambiar destino"), K_X, BS_SEC, sys.usb}, {TR("Instalar"), K_A, BS_PRI, nW > 0}};
            footer_bar(fb, 3, TR("Toca un paquete para seleccionarlo"));
            k |= vk_take();
            if (k & K_UP) wsel = sel_clamp(wsel - 1, nW); if (k & K_DOWN) wsel = sel_clamp(wsel + 1, nW);
            if ((k & K_X) && sys.usb) tgt_usb = !tgt_usb;
            scroll(wsel, &wtop, LVIS);
            if (k & K_B) st = S_WUPMENU;
            else if ((k & K_A) && nW) {
                if (!WP[wsel].valid) { snprintf(msg, sizeof msg, TR("Esa carpeta no parece un WUP valido.")); after = S_INSTALL; st = S_MSG; }
                else { run_install(WP[wsel].name, tgt_usb && sys.usb, msg, sizeof msg); after = S_INSTALL; st = S_MSG; }
            }
        } break;

        case S_USB: {
            char sub[160];
            if (g_xok) snprintf(sub, sizeof sub, TR("USB exFAT en %s   |   %d paquetes WUP   |   %s"), g_xdev, g_nxp, TR("se copian al disco y se instalan"));
            else snprintf(sub, sizeof sub, TR("Memoria USB exFAT  ->  disco duro de la Wii U (WFS)"));
            header(TR("Instalar desde EXFAT"), sub, true);
            if (!g_xok && !show_diag) {      // sin USB exFAT: solo un aviso claro (la lista tecnica queda en "Diagnostico")
                card(160, 170, 960, 270, 26, C_CARDBG);
                rrect(W / 2 - 38, 198, 76, 76, 38, C_ICBG); ico(1, W / 2, 236, C_ACC, C_ICBG);
                txt(F_L, TR("No se ha detectado un USB exFAT"), W / 2, 296, C_TXT, 1);
                tblock(TR("Conecta la memoria USB (formato exFAT): se busca sola cada pocos segundos."), 200, 352, 880, 40, 22, 13, false, C_DIM, 1, 0);
                tblock(TR("Si ya esta conectada y no aparece, pulsa + para ver el diagnostico."), 200, 392, 880, 32, 19, 11, false, C_DIM, 1, 0);
            } else if (show_diag) {
                card(120, 120, 1040, 480, 24, C_CARDBG);
                txt(F_M, TR("Dispositivos detectados por la consola"), 160, 136, C_TXT, 0);
                tblock(TR("Pulsa + para cerrar el diagnostico"), 160, 176, 960, 26, 19, 11, false, C_DIM, 0, 0);
                int nshow = g_nprobe > 11 ? 11 : g_nprobe;
                for (int i = 0; i < nshow; i++) {
                    char full[280], ln[256]; bool used = i == g_probe_sel;
                    snprintf(full, sizeof full, "%s%s", g_probe[i], used ? TR("   <- USADO COMO ORIGEN") : "");
                    (void)ln; tblock(full, 160, 208 + i * 24, 960, 24, 19, 11, false, used ? C_OK : ((!strncmp(g_probe[i], "Sin acceso", 10) || !strncmp(g_probe[i], "No access", 9)) ? C_DIM : C_TXT), 0, 1);
                }
                if (!g_xok) {
                    tblock(TR("Si el 2o USB sale \"NEUTRALIZADO por 5upartsd\": el plugin lo anulo porque su MBR no tiene una particion exFAT/NTFS (tipo 7) en la entrada 2, 3 o 4."), 160, 208 + nshow * 24 + 8, 960, 52, 19, 11, false, C_WARN, 0, 0);
                    tblock(TR("Solucion sin formatear: en un PC mueve su particion exFAT a la entrada 2 del MBR (entrada 1 vacia). No aceptes formatearlo en la Wii U."), 160, 208 + nshow * 24 + 64, 960, 52, 19, 11, false, C_WARN, 0, 0);
                }
            } else if (!g_nxp) {
                card(160, 190, 960, 200, 26, C_CARDBG);
                txt(F_L, TR("No hay carpetas WUP en el USB"), W / 2, 222, C_TXT, 1);
                tblock(TR("Cada juego debe estar en su carpeta con title.tmd, title.tik y archivos .app."), 190, 284, 900, 60, 22, 13, false, C_DIM, 1, 0);
            }
            if (!show_diag) list_drag(140, 116, 1000, LVIS * LROW, g_nxp, LVIS, &utop, &usel);
            for (int i = utop; i < g_nxp && i < utop + LVIS && !show_diag; i++) {
                int y = 118 + (i - utop) * LROW; bool s = i == usel; char sz[32];
                if (row_card(140, y, 1000, 60, s)) usel = i;
                tblock(g_xp[i].name, 172, y + 2, 520, 56, 28, 12, false, s ? C_WHITE : C_TXT, 0, 1);
                fmt_size(g_xp[i].total, sz, sizeof sz); txt(F_S, sz, 830, y + 16, s ? C_SELDIM : C_DIM, 2);
                txt(F_S, g_xp[i].valid ? TR("Valido") : TR("Incompleto"), 1108, y + 16, s ? C_WHITE : (g_xp[i].valid ? C_OK : C_BAD), 2);
            }
            if (!show_diag) scrollbar(W - 40, 118, LVIS * LROW - 10, g_nxp, LVIS, utop);
            txt(F_S, TR("Destino"), 160, 566, C_DIM, 0);
            { int r = seg2(260, 554, 520, 48, TR("Disco duro (WFS)"), TR("Memoria interna"), tgt_usb && sys.usb ? 0 : 1, sys.usb); if (r >= 0) tgt_usb = !r; }
            if (!sys.usb) tblock(TR("No hay disco USB formateado para Wii U"), 800, 556, 330, 44, 19, 11, false, C_WARN, 0, 1);
            bool can_inst = g_xok && g_nxp && !show_diag;
            FB fb[4] = {{TR("Volver"), K_B, BS_SEC, true}, {show_diag ? TR("Cerrar diagnostico") : TR("Diagnostico"), K_PLUS, BS_SEC, true}, {TR("Buscar de nuevo"), K_Y, BS_SEC, true}, {TR("Instalar"), K_A, BS_PRI, can_inst}};
            footer_bar(fb, 4, can_inst ? TR("Toca un paquete para seleccionarlo") : "");
            k |= vk_take();
            if (k & K_UP) usel = sel_clamp(usel - 1, g_nxp); if (k & K_DOWN) usel = sel_clamp(usel + 1, g_nxp);
            if ((k & K_X) && sys.usb) tgt_usb = !tgt_usb;
            if (k & K_Y) { busy(TR("Buscando USB exFAT...")); usb_scan(true); usel = 0; utop = 0; }
            else if (!g_xok && SDL_GetTicks() - g_last_usb_scan > 6000) { usb_scan(false); usel = 0; utop = 0; }   // busca sola al conectar el USB
            if (k & K_PLUS) show_diag = !show_diag;
            scroll(usel, &utop, LVIS);
            if (k & K_B) { usb_close(); show_diag = false; st = S_WUPMENU; }
            if (!(k & K_B) && (k & K_A) && g_nxp && !show_diag) {
                if (!g_xp[usel].valid) { snprintf(msg, sizeof msg, TR("Esa carpeta no parece un WUP valido (falta title.tmd, title.tik o .app).")); after = S_USB; st = S_MSG; }
                else { run_install_usb(&g_xp[usel], tgt_usb && sys.usb, msg, sizeof msg); after = S_USB; st = S_MSG; }
            }
        } break;

        case S_UNINST: {   // desinstalando en un hilo aparte: la pantalla sigue viva y muestra que esta haciendo
            background(TR("Desinstalando"), g_uj.t.name);
            card(190, 190, 900, 270, 26, C_CARDBG);
            tblock(g_ustat, 230, 222, 820, 70, 30, 14, false, C_TXT, 1, 1);
            bar(300, 330, 680, 24, 0.55, C_ACC, C_ACC2, true);
            tblock(TR("No apagues la consola ni quites la SD"), 230, 384, 820, 40, 22, 13, false, C_DIM, 1, 1);
            footer_bar(NULL, 0, "");
            k |= vk_take();
            if (g_uj.state == 2) { snprintf(msg, sizeof msg, "%s", g_uj.msg); cur = NULL; start_scan(); after = S_MENU; st = S_MSG; }
        } break;

        case S_MSG: {
            header(TR("Listo"), "", false);
            card(190, 200, 900, 280, 26, C_CARDBG);
            tblock(msg, 230, 226, 820, 228, 28, 14, false, C_TXT, 1, 1);
            FB fb[1] = {{TR("Continuar"), K_A, BS_PRI, true}};
            footer_bar(fb, 1, "");
            k |= vk_take();
            if (k & (K_A | K_B)) st = after;
        } break;
        }
        {   // sonidos: un "tick" al cambiar de opcion o de juego, y un tono al entrar/salir de una pantalla
            static int snap[16], p_st = -1; static uint32_t nframes;
            int cs[16] = {g_sel, g_psel, popt, wsel, usel, isel, saveopt, g_focus, g_panel, g_top, wopt, svsel, imsel, impopt, whosel, marked_count()};
            bool moved = false; for (int q = 0; q < 16; q++) if (cs[q] != snap[q]) { moved = true; snap[q] = cs[q]; }
            if (nframes++ > 3) { if (st != p_st) snd_play(st == S_MENU ? SND_BACK : SND_OK); else if (moved) snd_play(SND_MOVE); }
            p_st = st;
        }
        SDL_RenderPresent(R);
#ifdef UTOOLS_PREVIEW
        if (preview_frame(&k, ++frame)) run = false;
#endif
    }
    free_icons(); usb_close(); if (g_adev) SDL_CloseAudioDevice(g_adev);
    if (sys.mocha) Mocha_DeInitLibrary();
    TTF_Quit(); IMG_Quit(); SDL_Quit();
    return 0;
}
