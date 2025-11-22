# Procesos Pares (ST0257) – Biblioteca de comunicación entre procesos en Linux

Biblioteca en C++ (Linux/WSL) para lanzar un proceso hijo con `fork + execvp`, comunicarlo full‑duplex con dos `pipe(2)` y recibir respuestas mediante un hilo de escucha y un callback. Incluye un hijo de ejemplo (`eco_mayusculas`) y un demo de padre (`test_proceso_par`).

## Estructura del repositorio
```
.
├── README.md
├── Informacion_tecnica.md        # Detalle de arquitectura y decisiones
├── ST0257-C2566-3878-Practica-01.pdf
└── linux/
    ├── include/ProcesoPar.h      # API pública
    ├── lib/libprocesopar.a       # Librería estática (se genera con make)
    ├── src/                      # Implementación y demos
    │   ├── ProcesoParInterno.hpp
    │   ├── lanzarProcesoPar.cpp
    │   ├── destruirProcesoPar.cpp
    │   ├── enviarMensajeProcesoPar.cpp
    │   ├── establecerFuncionDeEscucha.cpp
    │   ├── hiloEscucha.cpp
    │   ├── eco_mayusculas.cpp    # Proceso B de ejemplo
    │   ├── test_proceso_par.cpp  # Proceso A de ejemplo
    │   └── Makefile
    └── README.md
    └── informacion_tecnica.md
```

## Arquitectura (cajas y flechas)
Comunicación full‑duplex con pipes y un hilo de escucha en el padre:
```
          Padre                          Hijo  ───────────│
            ├─ escribe ──pipe────────► lee (stdin)        │
            │                                             │
            └─ lee ◄───pipe────────── escribe (stdout) ◄──│
```

Flujo del demo `test_proceso_par`:
1. Padre crea pipes, hace `fork`, el hijo ejecuta `./eco_mayusculas`.
2. Padre registra callback y lanza el hilo de escucha.
3. Padre envía dos mensajes (con framing `[uint32_t len][datos]`).
4. Hijo lee, pasa a MAYÚSCULAS y responde con el mismo framing.
5. Hilo de escucha invoca el callback por cada respuesta.
6. Padre cierra comunicación y espera al hijo.

## API pública (`linux/include/ProcesoPar.h`)
- `Estado_t lanzarProcesoPar(const char *exe, const char **argv, ProcesoPar_t **pp);`
- `Estado_t destruirProcesoPar(ProcesoPar_t *pp);`
- `Estado_t enviarMensajeProcesoPar(ProcesoPar_t *pp, const char *msg, int len);`  
  Protocolo: `[uint32_t longitud][longitud bytes de datos]`.
- `Estado_t establecerFuncionDeEscucha(ProcesoPar_t *pp, Estado_t (*cb)(const char*, int));`
- Tipos y códigos: `Estado_t` (unsigned int), `ProcesoPar_t` opaco, `E_OK`, `E_PAR_INVALIDO`, `E_ERROR_SISTEMA`, `E_ERROR_MEMORIA`, `E_NO_INICIALIZADO`.

## Ejemplo rápido (padre)
```cpp
#include "ProcesoPar.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

Estado_t callback(const char* msg, int len) {
    std::cout << "[Callback] Recibido: " << std::string(msg, msg+len) << '\n';
    return E_OK;
}

int main() {
    ProcesoPar_t* pp = nullptr;
    const char* args[] = { "eco_mayusculas", nullptr };

    if (lanzarProcesoPar("./eco_mayusculas", args, &pp) != E_OK || !pp) return 1;
    establecerFuncionDeEscucha(pp, callback);

    std::string m = "hola mundo";
    enviarMensajeProcesoPar(pp, m.data(), (int)m.size());
    std::this_thread::sleep_for(std::chrono::seconds(1));
    destruirProcesoPar(pp);
}
```

## Ejemplo de salida del demo (con trazas del hijo)
```
----------------------------------------------
 [Hijo pid=12329, ppid=12323] eco_mayusculas listo (lee stdin, responde stdout)
----------------------------------------------
 [Hijo pid=12329][msg #1] Recibido (10 bytes) -> "HOLA MUNDO" -> enviando en MAYUSCULAS
==============================================
  Biblioteca de Procesos Par - Demo (Linux)
  Proceso A (padre PID=12323) <-> Proceso B (hijo)
==============================================

----- Creación -----
[Padre] Creando proceso par (fork + exec) -> ./eco_mayusculas
[Padre] Proceso par listo. Registrando callback de escucha.

----- Envío -----
[Padre][msg #1] Enviando -> "hola mundo"
[Padre] Esperando respuestas del Proceso B...
[Callback] Recibido: HOLA MUNDO
 [Hijo pid=12329][msg #2] Recibido (18 bytes) -> "ESTO ES UNA PRUEBA" -> enviando en MAYUSCULAS
[Padre][msg #2] Enviando -> "esto es una prueba"
[Padre] Esperando respuestas del Proceso B...
[Callback] Recibido: ESTO ES UNA PRUEBA

----- Cierre -----
[Padre] Finalizando proceso par y cerrando comunicación.
[Padre] Demo completada.
```
Solo padre/callback (ocultando stderr del hijo): `./test_proceso_par 2>/dev/null`.

## Pasos para principiantes (WSL/Ubuntu)
1. Abrir terminal WSL (Ubuntu).  
2. Instalar herramientas:  
   ```bash
   sudo apt update
   sudo apt install -y build-essential
   ```
3. Ir a tu carpeta de Documentos en Windows:  
   ```bash
   cd /mnt/c/Users/user/Documents
   ```
4. Clonar el repo:  
   ```bash
   git clone <URL_DEL_REPO>
   cd <CARPETA_DEL_REPO>
   ```
5. Compilar:  
   ```bash
   cd linux/src
   make
   ```
6. Ejecutar el demo:  
   ```bash
   ./test_proceso_par          # con trazas de hijo+padre
   ./test_proceso_par 2>/dev/null   # solo padre/callback
   ```
7. Limpiar (si necesitas recompilar desde cero):  
   ```bash
   make clean
   ```

## Uso en otros proyectos
- Incluye `linux/include/ProcesoPar.h`.
- Enlaza con `linux/lib/libprocesopar.a`:
  ```bash
  g++ -std=c++17 -Wall -Wextra -pthread \
      -I./linux/include \
      tu_programa.cpp \
      -L./linux/lib -lprocesopar \
      -o tu_programa
  ```

## Notas y limitaciones
- Solo Linux/WSL (usa llamadas POSIX: `pipe`, `fork`, `dup2`, `execvp`, `pthread`, `read`, `write`).
- Protocolo fijo longitud+datos; no hay timeouts ni control de tamaño máximo.
- El hijo de demo (`eco_mayusculas`) imprime en stderr para no interferir con stdout (protocolo).

## Más detalle
Consulta `Informacion_tecnica.md` para un desglose técnico de arquitectura, flujo, protocolo y decisiones de diseño. 
