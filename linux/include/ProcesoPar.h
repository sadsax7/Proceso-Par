#ifndef PROCESO_PAR_H
#define PROCESO_PAR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Tipo de estado general para todas las funciones de la librería.
typedef unsigned int Estado_t;

// Códigos de estado básicos.
enum {
    E_OK = 0,              // Operación exitosa
    E_PAR_INVALIDO = 1,    // Parámetro de entrada inválido
    E_ERROR_SISTEMA = 2,   // Error en llamada al sistema (fork, pipe, read, write, pthread_create)
    E_ERROR_MEMORIA = 3,   // Error al reservar memoria
    E_NO_INICIALIZADO = 4  // ProcesoPar_t no inicializado / proceso terminado
};

// Descriptor opaco del proceso par. Su contenido real se define sólo en la implementación en C++.
typedef struct ProcesoPar ProcesoPar_t;

// Lanza el proceso par, establece la comunicación vía pipes y crea la estructura de control.
Estado_t lanzarProcesoPar(const char *nombreArchivoEjecutable,
                          const char **listaLineaComando,
                          ProcesoPar_t **procesoPar);

// Destruye el proceso par, cierra la comunicación y libera recursos.
Estado_t destruirProcesoPar(ProcesoPar_t *procesoPar);

// Envía un mensaje arbitrario al proceso par.
Estado_t enviarMensajeProcesoPar(ProcesoPar_t *procesoPar,
                                 const char *mensaje,
                                int longitud);

// Registra una función de callback que se invoca cuando llegan mensajes desde el proceso par.
Estado_t establecerFuncionDeEscucha(ProcesoPar_t *procesoPar,
                                    Estado_t (*f)(const char*, int));

#ifdef __cplusplus
}
#endif

#endif // PROCESO_PAR_H
