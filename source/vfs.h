// Archivos de la SD (stdio) y de un USB exFAT (FatFs, rutas "0:/...") con las mismas funciones.
#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { char name[256]; bool dir; uint64_t size; } VEnt;
typedef struct VFile VFile;
void vf_init(int fsa);                                 // cliente FSA desbloqueado
bool vf_usb_mount(void);
bool vf_usb_alive(void);
void vf_usb_unmount(void);
int vf_list(const char *path, VEnt *out, int max);     // -1 = error
int vf_type(const char *path);                         // -1 no existe, 0 archivo, 1 carpeta
VFile *vf_open(const char *path, bool write);
int vf_read(VFile *f, void *buf, int n);               // -1 = error
bool vf_write(VFile *f, const void *buf, int n);
bool vf_close(VFile *f);
bool vf_mkdir(const char *path);
bool vf_remove(const char *path);                      // archivo o carpeta vacia
bool vf_rename(const char *from, const char *to);      // misma unidad
int64_t vf_size(const char *path);                      // -1 si no existe
