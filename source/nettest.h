// Test de velocidad de Internet para UTools (HTTP sobre sockets, sin TLS).
// Mide latencia (TCP), descarga y subida con varias conexiones en paralelo. Todos los valores son reales:
// los bytes se cuentan al recibirlos / enviarlos, el tiempo se mide con el contador de alta resolucion y
// el porcentaje es bytes_transferidos / bytes_objetivo de la fase.
#ifndef NETTEST_H
#define NETTEST_H
#include <stdint.h>

enum { NT_IDLE = 0, NT_PING = 1, NT_DOWN = 2, NT_UP = 3 };
enum { NT_DIR_DOWN = 0, NT_DIR_UP = 1 };
enum { NTS_PEND = 0, NTS_RUN = 1, NTS_OK = 2, NTS_ERR = -1 };

typedef struct {
    volatile int state;                 // NTS_*
    volatile uint64_t bytes, target;    // bytes reales transferidos y objetivo de la fase
    volatile double secs;               // tiempo transcurrido de la fase (s)
    volatile double live;               // velocidad de los ultimos ~1,5 s (Mbit/s)
    volatile double mbps;               // resultado final: media de toda la fase (Mbit/s)
    int conns;                          // conexiones usadas
    char server[64];                    // servidor usado
    char note[120];                     // aviso / motivo del error
} NTDir;

typedef struct {
    volatile int run, cancel, phase;    // phase: NT_*
    volatile int ping_state;            // NTS_*
    volatile double ping_ms, jitter_ms; // latencia media y variacion (TCP connect)
    char ping_server[64], ping_note[120];
    NTDir d[2];                         // [0] descarga, [1] subida
} NetTest;

extern NetTest NT;

// Lanza el test en un hilo (no bloquea). size_mb = datos a mover en cada sentido (10, 25, 50, 100...).
void nettest_start(int size_mb);

#endif
