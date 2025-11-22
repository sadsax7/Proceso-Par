# Información técnica – Biblioteca de Procesos Par (Linux)

## Resumen funcional
- API para que un proceso A (padre) lance y controle un proceso B (hijo) con comunicación full‑duplex vía dos `pipe(2)`.
- Funciones públicas (en `linux/include/ProcesoPar.h`):
  - `lanzarProcesoPar`: crea pipes, `fork` + `execvp` del hijo, lanza hilo de escucha y devuelve un `ProcesoPar_t*` opaco.
  - `enviarMensajeProcesoPar`: envía mensajes con framing `[uint32_t longitud][datos]` por la pipe padre→hijo.
  - `establecerFuncionDeEscucha`: registra un callback invocado por el hilo de escucha al recibir mensajes del hijo.
  - `destruirProcesoPar`: marca inactivo, cierra fds, `waitpid` al hijo, `pthread_join` al hilo y libera recursos.

## Arquitectura y flujo
1) **Creación (`lanzarProcesoPar`)**
   - Dos pipes: padre→hijo (STDIN hijo) y hijo→padre (STDOUT hijo).
   - `fork()`:
     - Hijo duplica extremos a stdin/stdout, cierra los demás, ejecuta `execvp(exe, argv)`. Si falla, `_exit(127)`.
     - Padre cierra extremos no usados, crea `ProcesoPar` (pid, fds, callback=nullptr, `activo=true`), lanza `pthread` de escucha, retorna `E_OK` y `ProcesoPar_t*`.

2) **Comunicación**
   - Envío (padre): `enviarMensajeProcesoPar` escribe longitud (uint32_t) y datos con `escribirTodo` (reintentos en EINTR, exige completar).
   - Recepción (padre): `hiloEscucha` lee longitud (4 bytes) y cuerpo exacto con `leerTodo`; si hay callback, lo invoca con (char*, int). Ante lectura parcial/EOF, sale y marca inactivo.
   - Hijo de ejemplo (`eco_mayusculas`): lee framing, convierte a mayúsculas y responde con el mismo framing.

3) **Destrucción (`destruirProcesoPar`)**
   - Marca `activo=false`, cierra fds, `waitpid` al hijo, une el hilo si seguía activo, `delete pp`.

## Componentes
- `linux/include/ProcesoPar.h`: API pública, tipos (`Estado_t`, `ProcesoPar_t` opaco) y códigos (`E_OK`, `E_PAR_INVALIDO`, `E_ERROR_SISTEMA`, `E_ERROR_MEMORIA`, `E_NO_INICIALIZADO`).
- `linux/src/ProcesoParInterno.hpp`: estructura interna `ProcesoPar` (pid, fd_escritura, fd_lectura, hilo, callback, flag `activo`) y helpers `escribirTodo` / `leerTodo`.
- Implementación: `lanzarProcesoPar.cpp`, `destruirProcesoPar.cpp`, `enviarMensajeProcesoPar.cpp`, `establecerFuncionDeEscucha.cpp`, `hiloEscucha.cpp`.
- Ejemplos: hijo `eco_mayusculas.cpp`, padre `test_proceso_par.cpp`.
- Build: `linux/src/Makefile` genera `../lib/libprocesopar.a`, `eco_mayusculas`, `test_proceso_par`.

## Protocolo de mensajes
- Framing fijo: `[uint32_t longitud][longitud bytes de datos]`.
- Lecturas/escrituras robustas: reintentan en EINTR y validan tamaño completo; si parcial/EOF, el hilo corta para evitar datos corruptos.

## Ejecución de prueba
```bash
cd linux/src
make
./test_proceso_par          # con trazas del hijo y del padre
./test_proceso_par 2>/dev/null   # solo padre + callback
```

## Diseño y decisiones
- `ProcesoPar_t` opaco para ocultar implementación.
- Hilo de escucha dedicado para no bloquear el hilo principal.
- Protocolo longitud+datos para evitar buffers fijos y fragmentación accidental.
- Limpieza ordenada: cierre de fds, `waitpid`, `pthread_join`.
- La demo incluye pausas breves para apreciar el flujo en consola.

## Posibles extensiones
- Canal de control para detectar fallo de `execvp` en el padre.
- Timeouts/cancelación en el hilo de escucha.
- Límite configurable de tamaño de mensaje.
- Port a Windows (CreateProcess + pipes Win32) para modalidad grupal.
