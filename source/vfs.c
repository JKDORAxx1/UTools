#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#define DIR FF_DIR
#include "ff.h"
#include "diskio.h"
#undef DIR
#ifdef UTOOLS_PREVIEW
#include "preview_stubs.h"
#else
#include <coreinit/filesystem_fsa.h>
#include <mocha/fsa.h>
#endif
#include "vfs.h"
#include "ftp.h"

static int g_c, g_h = -1; static unsigned g_ss = 512; static FATFS g_fs;
static uint8_t *g_b;                                    // buffer alineado para el acceso directo
#define NSEC 32
DSTATUS disk_status(BYTE d) { return g_h < 0 ? STA_NOINIT : 0; }
DSTATUS disk_initialize(BYTE d) { return disk_status(d); }
static DRESULT xfer(BYTE *p, LBA_t lba, UINT n, bool wr) {
    while (n) {
        UINT k = n > NSEC ? NSEC : n; int e;
        if (wr) { memcpy(g_b, p, k * g_ss); e = (int)FSAEx_RawWriteEx(g_c, g_b, g_ss, k, lba, g_h); }
        else { e = (int)FSAEx_RawReadEx(g_c, g_b, g_ss, k, lba, g_h); if (e >= 0) memcpy(p, g_b, k * g_ss); }
        if (e < 0) return RES_ERROR;
        p += k * g_ss; lba += k; n -= k;
    }
    return RES_OK;
}
DRESULT disk_read(BYTE d, BYTE *p, LBA_t lba, UINT n) { return xfer(p, lba, n, false); }
DRESULT disk_write(BYTE d, const BYTE *p, LBA_t lba, UINT n) { return xfer((BYTE *)p, lba, n, true); }
DRESULT disk_ioctl(BYTE d, BYTE cmd, void *p) {
    if (cmd == GET_SECTOR_SIZE) *(WORD *)p = (WORD)g_ss;
    return cmd == CTRL_SYNC || cmd == GET_SECTOR_SIZE ? RES_OK : RES_PARERR;
}
void vf_usb_unmount(void) { if (g_h >= 0) { f_mount(NULL, "0:", 0); FSAEx_RawCloseEx(g_c, g_h); g_h = -1; } }
// Busca el primer /dev/usbNN con un volumen exFAT. El disco WFS de la consola no monta y no se toca.
void vf_init(int fsa) { g_c = fsa; }
bool vf_usb_alive(void) { return g_h >= 0 && (int)FSAEx_RawReadEx(g_c, g_b, g_ss, 1, 0, g_h) >= 0; }
bool vf_usb_mount(void) {
    vf_usb_unmount();
    if (!g_b) g_b = (uint8_t *)memalign(0x40, NSEC * 4096);
    if (!g_b) return false;
    for (int i = 1; i <= 8; i++) {
        char dev[24]; snprintf(dev, sizeof dev, "/dev/usb%02d", i); int32_t h;
        if ((int)FSAEx_RawOpenEx(g_c, dev, &h) < 0) continue;
        g_h = h;
        for (g_ss = 512; g_ss <= 4096; g_ss *= 8) {
            if (f_mount(&g_fs, "0:", 1) == FR_OK && g_fs.fs_type == FS_EXFAT) return true;
            f_mount(NULL, "0:", 0);
        }
        FSAEx_RawCloseEx(g_c, g_h); g_h = -1;
    }
    return false;
}
static bool isusb(const char *p) { return p[0] == '0' && p[1] == ':'; }
static bool isftp(const char *p) { return !strncmp(p, "ftp:/", 5); }      // unidad FTP: "ftp:/ruta" -> ruta del servidor "/ruta"
#define FP(p) ((p) + 4)
struct VFile { bool usb; FILE *s; FIL f; FtpFile *ft; };
VFile *vf_open(const char *p, bool wr) {
    VFile *v = (VFile *)calloc(1, sizeof *v); if (!v) return NULL;
    if (isftp(p)) { v->ft = ftpc_open(FP(p), wr); if (v->ft) return v; free(v); return NULL; }
    v->usb = isusb(p);
    if (v->usb ? f_open(&v->f, p, wr ? FA_WRITE | FA_CREATE_NEW : FA_READ) == FR_OK : (v->s = fopen(p, wr ? "wb" : "rb")) != NULL) return v;
    free(v); return NULL;
}
int vf_read(VFile *v, void *b, int n) {
    if (v->ft) return ftpc_read(v->ft, b, n);
    if (v->usb) { UINT r = 0; return f_read(&v->f, b, n, &r) == FR_OK ? (int)r : -1; }
    int r = (int)fread(b, 1, n, v->s); return ferror(v->s) ? -1 : r;
}
bool vf_write(VFile *v, const void *b, int n) {
    if (v->ft) return ftpc_write(v->ft, b, n);
    if (v->usb) { UINT w = 0; return f_write(&v->f, b, n, &w) == FR_OK && (int)w == n; }
    return (int)fwrite(b, 1, n, v->s) == n;
}
bool vf_close(VFile *v) { if (v->ft) { bool r = ftpc_close(v->ft); free(v); return r; } bool ok = v->usb ? f_close(&v->f) == FR_OK : fclose(v->s) == 0; free(v); return ok; }
int vf_type(const char *p) {
    if (isftp(p)) return ftpc_type(FP(p));
    if (isusb(p)) { FILINFO i; if (strlen(p) <= 3) return 1; if (f_stat(p, &i) != FR_OK) return -1; return (i.fattrib & AM_DIR) ? 1 : 0; }
    struct stat s; if (stat(p, &s) != 0) return -1; return S_ISDIR(s.st_mode) ? 1 : 0;
}
int vf_list(const char *p, VEnt *o, int max) {
    int n = 0;
    if (isftp(p)) return ftpc_list(FP(p), o, max);
    if (isusb(p)) {
        FF_DIR d; FILINFO i; if (f_opendir(&d, p) != FR_OK) return -1;
        while (n < max && f_readdir(&d, &i) == FR_OK && i.fname[0]) { snprintf(o[n].name, 256, "%s", i.fname); o[n].dir = i.fattrib & AM_DIR; o[n].size = i.fsize; n++; }
        f_closedir(&d); return n;
    }
    if (g_c > 0 && !strncmp(p, "sd:/", 4)) {
        char v[1024]; snprintf(v, sizeof v, "/vol/external01/%s", p + 4);
        FSADirectoryHandle h;
        if (FSAOpenDir(g_c, v, &h) == FS_ERROR_OK) {
            static FSADirectoryEntry it __attribute__((aligned(0x40)));
            while (n < max && FSAReadDir(g_c, h, &it) == FS_ERROR_OK) { snprintf(o[n].name, 256, "%s", it.name); o[n].dir = (it.info.flags & FS_STAT_DIRECTORY) != 0; o[n].size = it.info.size; n++; }
            FSACloseDir(g_c, h); return n;
        }
    }
    DIR *d = opendir(p); if (!d) return -1; struct dirent *e;
    while (n < max && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        snprintf(o[n].name, 256, "%s", e->d_name); o[n].dir = e->d_type == DT_DIR; o[n].size = 0; n++;     // sin stat(): es lento en carpetas grandes
    }
    closedir(d); return n;
}
bool vf_mkdir(const char *p) { if (isftp(p)) return ftpc_mkdir(FP(p)); return isusb(p) ? f_mkdir(p) == FR_OK : mkdir(p, 0777) == 0; }
bool vf_remove(const char *p) { if (isftp(p)) return ftpc_remove(FP(p)); return isusb(p) ? f_unlink(p) == FR_OK : (vf_type(p) == 1 ? rmdir(p) : unlink(p)) == 0; }
bool vf_rename(const char *a, const char *b) { if (isftp(a)) return isftp(b) && ftpc_rename(FP(a), FP(b)); return isusb(a) ? f_rename(a, b) == FR_OK : rename(a, b) == 0; }
int64_t vf_size(const char *p) {
    if (isftp(p)) return -1;
    if (isusb(p)) { FILINFO i; return f_stat(p, &i) == FR_OK ? (int64_t)i.fsize : -1; }
    struct stat s; return stat(p, &s) == 0 ? (int64_t)s.st_size : -1;
}
