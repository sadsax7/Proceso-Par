#pragma once

#include <atomic>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <cstdint>
#include <errno.h>

#include "ProcesoPar.h"


// Estructura real usada internamente por la librería para representar al proceso par.
struct ProcesoPar {
    pid_t pid;                               // PID del proceso hijo que se lanza con fork()
    int fd_escritura;                        // pipe: padre -> hijo (escribe el padre)
    int fd_lectura;                          // pipe: hijo -> padre (lee el padre)
    pthread_t hilo_escucha;                  // hilo que escucha mensajes del hijo
    Estado_t (*callback)(const char*, int);  // función de callback registrada por el usuario
    std::atomic<bool> activo;                // indica si el proceso sigue activo
};

// Función ejecutada por el hilo de escucha.
void* hiloEscucha(void* arg);

// Funciones para leer/escribir exactamente N bytes sobre un descriptor.
inline bool escribirTodo(int fd, const void* buffer, size_t nbytes) {
    const uint8_t* ptr = static_cast<const uint8_t*>(buffer);
    size_t total = 0;
    while (total < nbytes) {
        ssize_t escritos = ::write(fd, ptr + total, nbytes - total);
        if (escritos < 0) {
            if (errno == EINTR) continue; // reintentar si fue interrumpido
            return false;
        }
        if (escritos == 0) {
            // No se pudo escribir más.
            return false;
        }
        total += static_cast<size_t>(escritos);
    }
    return true;
}

inline ssize_t leerTodo(int fd, void* buffer, size_t nbytes) {
    uint8_t* ptr = static_cast<uint8_t*>(buffer);
    size_t total = 0;
    while (total < nbytes) {
        ssize_t leidos = ::read(fd, ptr + total, nbytes - total);
        if (leidos < 0) {
            if (errno == EINTR) continue; // reintentar si fue interrumpido
            return -1;                    // error real
        }
        if (leidos == 0) {
            // EOF antes de completar
            break;
        }
        total += static_cast<size_t>(leidos);
    }
    return static_cast<ssize_t>(total);
}
