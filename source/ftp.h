// FTP para UTools: cliente (unidad "ftp:/" del explorador) y servidor (la consola comparte la SD y el USB).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "vfs.h"

// ---------- cliente ----------
typedef struct FtpFile FtpFile;
bool ftpc_connect(const char *host, int port, const char *user, const char *pass, char *err, int en);
void ftpc_disconnect(void);
bool ftpc_active(void);
const char *ftpc_host(void);
// Las rutas son las del servidor, empezando por "/" (el explorador las pasa sin el prefijo "ftp:").
int ftpc_list(const char *path, VEnt *out, int max);     // -1 = error
int ftpc_type(const char *path);                         // -1 no existe, 0 archivo, 1 carpeta
FtpFile *ftpc_open(const char *path, bool write);
int ftpc_read(FtpFile *f, void *buf, int n);             // -1 = error, 0 = fin
bool ftpc_write(FtpFile *f, const void *buf, int n);
bool ftpc_close(FtpFile *f);
bool ftpc_mkdir(const char *path);
bool ftpc_remove(const char *path);                      // archivo o carpeta vacia
bool ftpc_rename(const char *from, const char *to);

// ---------- servidor ----------
typedef struct {
    volatile int run;                   // 1 = escuchando
    volatile int clients;               // clientes conectados ahora
    volatile int kb_in, kb_out;         // KB recibidos (subidos a la consola) y enviados (descargados de la consola)
    int port, readonly, usb;
    char ip[24], user[24], pass[24];    // pass vacia = sin contrasena
    char last[160];                     // ultimo evento
} FtpSrv;
extern FtpSrv FS;
bool ftps_start(int port, bool usepass, bool readonly, char *err, int en);   // monta el USB si lo hay
void ftps_stop(void);
void ftp_local_ip(char *out, int n);                     // IP local de la consola ("" si no hay red)
