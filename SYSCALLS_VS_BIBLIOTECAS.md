# SYSCALLS vs FUNCIONES C++ en ProcesoPares

---

## RESUMEN EJECUTIVO

Tu aplicación usa **AMBAS**:
- **Llamadas al Sistema (SYSCALLS)**: 11 llamadas POSIX
- **Funciones C++**: De bibliotecas estándar

| Categoría | Cantidad | Ejemplos |
|-----------|----------|----------|
| **SYSCALLS** | 11 | fork(), pipe(), execvp(), read(), write() |
| **Funciones C++** | 5+ | std::string, std::atomic, std::this_thread |
| **Funciones C puro** | 3 | toupper(), getpid(), getppid() |

---

## 1. SYSCALLS (Llamadas al Sistema)

### ¿Qué es una SYSCALL?

Una **llamada al sistema** es una función que:
- **Requiere privilegios del kernel** (modo kernel)
- **NO se ejecuta en tu código**, se ejecuta en el kernel de Linux
- **Interactúa directamente con hardware/recursos**
- Ejemplo: Crear un proceso, leer/escribir archivo

En C/C++, se invoca así:
```cpp
::write(fd, buffer, count);  // :: = namespace global (POSIX)
```

### LISTA DE TODAS LAS SYSCALLS EN TU PROYECTO

#### 1. `pipe()` - Crear tuberías

**Ubicación:** `lanzarProcesoPar.cpp` línea 24-29
```cpp
if (::pipe(pipe_padre_hijo) == -1)  {
    return E_ERROR_SISTEMA;
}
```

**¿Qué hace?**
- Crea un tubo unidireccional de comunicación
- Retorna dos file descriptors: [0] lectura, [1] escritura
- Conecta dos procesos

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel
- Kernel asigna buffers internos para la pipe

**Ejemplo de uso:**
```
int fd[2];
::pipe(fd);
// fd[0] = 3 (lectura)
// fd[1] = 4 (escritura)
```

---

#### 2. `fork()` - Crear proceso hijo

**Ubicación:** `lanzarProcesoPar.cpp` línea 31
```cpp
pid_t pid = ::fork();
```

**¿Qué hace?**
- Crea una copia exacta del proceso actual
- El padre sigue en una línea, el hijo en otra
- Retorna PID del hijo en padre, 0 en hijo

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Duplicar memoria
  - Crear entrada en tabla de procesos
  - Copiar file descriptors

**Ejemplo de uso:**
```
pid = ::fork();
if (pid == 0) {
    // Código del HIJO
} else if (pid > 0) {
    // Código del PADRE (pid = PID del hijo)
} else {
    // ERROR (pid = -1)
}
```

---

#### 3. `dup2()` - Duplicar file descriptors

**Ubicación:** `lanzarProcesoPar.cpp` líneas 46-47
```cpp
::dup2(pipe_padre_hijo[0], STDIN_FILENO);   // stdin → pipe de lectura
::dup2(pipe_hijo_padre[1], STDOUT_FILENO);  // stdout → pipe de escritura
```

**¿Qué hace?**
- Copia un file descriptor a otro número
- Efectivamente "redirige" stdin/stdout

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Modificar tabla de file descriptors del proceso
  - Redirigir entrada/salida

**Ejemplo de uso:**
```
::dup2(fd[0], 0);  // Copia fd[0] a descriptor 0 (stdin)
                   // Ahora read(0, ...) = read(fd[0], ...)
```

---

#### 4. `close()` - Cerrar file descriptors

**Ubicación:** Múltiples ubicaciones (lanzarProcesoPar.cpp, destruirProcesoPar.cpp)
```cpp
::close(pipe_padre_hijo[0]);
::close(pipe_padre_hijo[1]);
::close(pipe_hijo_padre[0]);
::close(pipe_hijo_padre[1]);
::close(pp->fd_lectura);
::close(pp->fd_escritura);
```

**¿Qué hace?**
- Cierra un file descriptor
- Libera el recurso en el kernel
- Después no puedes usar ese descriptor

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Marcar descriptor como cerrado
  - Liberar buffers asociados
  - Actualizar tabla de descriptores

**Ejemplo de uso:**
```
::close(4);  // Cierra descriptor 4
             // Siguiente write(4, ...) = ERROR
```

---

#### 5. `execvp()` - Ejecutar nuevo programa

**Ubicación:** `lanzarProcesoPar.cpp` línea 52
```cpp
::execvp(nombreArchivoEjecutable, argv);
```

**¿Qué hace?**
- Reemplaza el proceso actual con otro programa
- Busca en PATH si no es ruta absoluta
- NO retorna (el proceso se reemplaza)

**¿Es SYSCALL?** ✅ **SÍ** (en realidad, es `execve()` bajo el hood)
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Cargar nuevo programa en memoria
  - Inicializar estructuras
  - Mantener file descriptors heredados

**Ejemplo de uso:**
```
const char* args[] = {"eco_mayusculas", nullptr};
::execvp("./eco_mayusculas", args);
// Si falla, retorna -1
// Si éxito, NUNCA retorna (el proceso es otro ahora)
```

---

#### 6. `_exit()` - Terminar proceso

**Ubicación:** `lanzarProcesoPar.cpp` línea 55
```cpp
_exit(127);  // Termina el proceso inmediatamente
```

**¿Qué hace?**
- Termina el proceso actual
- No ejecuta destructores (es "bruto")
- Retorna código de salida al padre

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Liberar recursos del proceso
  - Actualizar tabla de procesos
  - Notificar al padre (mediante SIGCHLD)

**Nota:**
- `_exit()` es diferente a `exit()`
- `exit()` limpia (flush buffers, ejecuta destructores)
- `_exit()` es inmediato

**Ejemplo de uso:**
```
::_exit(0);   // Éxito
::_exit(127); // Error (execvp falló)
```

---

#### 7. `kill()` - Enviar señal a proceso

**Ubicación:** `lanzarProcesoPar.cpp` línea 73
```cpp
::kill(pid, SIGTERM);  // Envía SIGTERM al proceso hijo
```

**¿Qué hace?**
- Envía una señal a un proceso
- SIGTERM = "Termina amablemente"
- Kernel entrega la señal al proceso

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<signal.h>`
- Requiere kernel para:
  - Verificar permisos
  - Entregar señal
  - Interrumpir proceso en ejecución

**Ejemplo de uso:**
```
::kill(12345, SIGTERM);  // Termina proceso 12345
::kill(12345, SIGKILL);  // Mata proceso 12345 (no ignorable)
```

---

#### 8. `waitpid()` - Esperar a proceso hijo

**Ubicación:** Múltiples ubicaciones (lanzarProcesoPar.cpp, destruirProcesoPar.cpp)
```cpp
::waitpid(pid, nullptr, 0);
```

**¿Qué hace?**
- Bloquea el proceso padre hasta que el hijo termine
- Recolecta el estado de salida del hijo
- Limpia la entrada en tabla de procesos (zombie)

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<sys/wait.h>`
- Requiere kernel para:
  - Bloquear el proceso
  - Monitorear estado del hijo
  - Limpiar tabla de procesos

**Ejemplo de uso:**
```
int status;
::waitpid(pid, &status, 0);  // Espera al proceso
// status = cómo salió el proceso
// WIFEXITED(status) = ¿terminó normalmente?
// WEXITSTATUS(status) = código de salida
```

---

#### 9. `read()` - Leer de file descriptor

**Ubicación:** `ProcesoParInterno.hpp` línea 46 (en leerTodo())
```cpp
ssize_t leidos = ::read(fd, ptr + total, nbytes - total);
```

**¿Qué hace?**
- Lee datos de un file descriptor
- Bloquea si no hay datos disponibles
- Retorna cantidad de bytes leídos

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Acceder a la pipe/archivo
  - Transferir datos a user space
  - Manejar EOF

**Ejemplo de uso:**
```
char buffer[100];
ssize_t n = ::read(fd, buffer, 100);
// n = cantidad de bytes leídos
// n = 0 significa EOF
// n < 0 significa error
```

---

#### 10. `write()` - Escribir en file descriptor

**Ubicación:** `ProcesoParInterno.hpp` línea 32 (en escribirTodo())
```cpp
ssize_t escritos = ::write(fd, ptr + total, nbytes - total);
```

**¿Qué hace?**
- Escribe datos en un file descriptor
- Puede escribir menos bytes que pidió (buffering)
- Retorna cantidad de bytes escritos

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Acceder a la pipe/archivo
  - Transferir datos de user space a kernel
  - Manejar pipe llena

**Ejemplo de uso:**
```
const char* msg = "HOLA";
ssize_t n = ::write(fd, msg, 4);
// n = cantidad de bytes escritos
// n puede ser < 4 si la pipe está llena
```

---

#### 11. `pthread_create()` - Crear thread

**Ubicación:** `lanzarProcesoPar.cpp` línea 85
```cpp
int rc = ::pthread_create(&pp->hilo_escucha, nullptr, hiloEscucha, pp);
```

**¿Qué hace?**
- Crea un nuevo hilo en el mismo proceso
- El nuevo hilo ejecuta la función `hiloEscucha()`
- Ambos comparten memoria, file descriptors, etc.

**¿Es SYSCALL?** ✅ **SÍ** (técnicamente, es `clone()` bajo el hood)
- Definida en: `<pthread.h>`
- Requiere kernel para:
  - Crear estructura de hilo
  - Asignar stack del hilo
  - Registrar en tabla de threads

**Ejemplo de uso:**
```
pthread_t tid;
::pthread_create(&tid, nullptr, funcion, argumento);
// tid = identificador del nuevo hilo
// Nuevo hilo comienza a ejecutar funcion(argumento)
```

---

#### 12. BONUS: `pthread_join()` - Esperar a thread

**Ubicación:** `destruirProcesoPar.cpp` línea 73
```cpp
::pthread_join(pp->hilo_escucha, nullptr);
```

**¿Qué hace?**
- Bloquea hasta que el thread termine
- Recolecta su valor de retorno (si hay)
- Libera recursos del thread

**¿Es SYSCALL?** ✅ **SÍ** (es `futex()` bajo el hood)
- Definida en: `<pthread.h>`
- Requiere kernel para:
  - Bloquear el hilo actual
  - Monitorear estado del otro hilo
  - Sincronización entre hilos

**Ejemplo de uso:**
```
void* result;
::pthread_join(tid, &result);
// Espera a que tid termine
// result = lo que retornó el thread
```

---

#### 13. BONUS: `getpid()` - Obtener PID

**Ubicación:** `test_proceso_par.cpp` línea 20, `eco_mayusculas.cpp` línea 20
```cpp
pid_t pid = ::getpid();
```

**¿Qué hace?**
- Retorna el Process ID del proceso actual

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`
- Requiere kernel para:
  - Buscar en tabla de procesos
  - Retornar el PID

---

#### 14. BONUS: `getppid()` - Obtener PID del padre

**Ubicación:** `eco_mayusculas.cpp` línea 21
```cpp
pid_t ppid = ::getppid();
```

**¿Qué hace?**
- Retorna el PID del proceso padre

**¿Es SYSCALL?** ✅ **SÍ**
- Definida en: `<unistd.h>`

---

## 2. FUNCIONES C++ (Bibliotecas estándar)

### ¿Qué es una función C++?

Una función que:
- **Se ejecuta en tu código** (user space)
- **NO requiere kernel**
- **Está en una librería de C++** (STL, pthreads, etc.)

### LISTA DE FUNCIONES C++ EN TU PROYECTO

#### 1. `std::string` - Manejo de strings dinámicos

**Ubicación:** Múltiples archivos
```cpp
std::string s(msg, msg + len);           // Constructor
std::string buffer;
buffer.resize(longitud);                 // Método
buffer.data();                           // Método
s.c_str();                               // Método
```

**¿Es SYSCALL?** ❌ **NO**
- Es una clase de C++ (STL)
- Maneja memoria dinámicamente
- No requiere kernel
- Se ejecuta completamente en tu proceso

**¿Qué tiene que ver con sistema?**
- Usa `new`/`delete` para memoria (que sí usa SYSCALL `brk()` internamente)
- Pero tú no llamas `brk()` directamente

---

#### 2. `std::atomic<bool>` - Variables atómicas

**Ubicación:** `ProcesoParInterno.hpp` línea 20
```cpp
std::atomic<bool> activo;
pp->activo.store(true);                  // Método
bool val = pp->activo.load();            // Método
bool old = pp->activo.exchange(false);   // Método
```

**¿Es SYSCALL?** ❌ **NO** (en la mayoría de casos)
- Es una clase de C++11 (STL)
- Usa instrucciones de CPU para atomicidad
- En algunos casos, usa `futex()` syscall (optimización)

**¿Qué hace?**
- Garantiza operaciones thread-safe sin locks
- `.load()`: Lee el valor sin race conditions
- `.store()`: Escribe el valor sin race conditions
- `.exchange()`: Lee y escribe atómicamente

---

#### 3. `std::this_thread::sleep_for()` - Dormir el hilo

**Ubicación:** `test_proceso_par.cpp` líneas múltiples
```cpp
std::this_thread::sleep_for(std::chrono::seconds(2));
```

**¿Es SYSCALL?** ⚠️ **Parcialmente**
- Es función C++ de `<thread>`
- Internamente usa `nanosleep()` o `clock_nanosleep()` (SYSCALLS)
- Pero tú no llamas la syscall directamente

---

#### 4. `std::cout` / `std::cerr` - Output streams

**Ubicación:** Múltiples archivos
```cpp
std::cout << "mensaje" << std::endl;
std::cerr << "error" << std::endl;
::fprintf(stderr, "formato");
```

**¿Es SYSCALL?** ⚠️ **Parcialmente**
- Es clase de C++ (STL)
- Internamente usa `write()` (SYSCALL) cuando hace flush
- Pero C++ bufferea el output (no llama write() cada línea)

---

#### 5. `std::toupper()` - Convertir a mayúscula

**Ubicación:** `eco_mayusculas.cpp` línea 39
```cpp
c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
```

**¿Es SYSCALL?** ❌ **NO**
- Es función C++ (o función C puro de `<cctype>`)
- Simple lookup en tabla de ASCII
- No interactúa con sistema

---

#### 6. `new` / `delete` - Asignación de memoria

**Ubicación:** `lanzarProcesoPar.cpp` línea 68
```cpp
ProcesoPar *pp = new (std::nothrow) ProcesoPar;
delete pp;
```

**¿Es SYSCALL?** ⚠️ **Parcialmente**
- Operador de C++
- Internamente usa `malloc()` (que usa `brk()` o `mmap()` SYSCALLS)
- Pero tú no llamas la syscall directamente

---

#### 7. `static_cast<>()` - Conversión de tipos

**Ubicación:** Múltiples ubicaciones
```cpp
static_cast<uint32_t>(longitud)
static_cast<char*>(buffer)
static_cast<size_t>(leidos)
```

**¿Es SYSCALL?** ❌ **NO**
- Es operador de C++
- Pura conversión de tipos (compile-time)
- No requiere sistema

---

## 3. FUNCIONES C PURO (Bibliotecas C estándar)

#### 1. `toupper()` - Mayúscula (C puro)

**Ubicación:** `eco_mayusculas.cpp`
```cpp
c = ::toupper(c);
```

**¿Es SYSCALL?** ❌ **NO**
- Función C puro (no depende de sistema)

---

#### 2. `getpid()` / `getppid()` - IDs de proceso

Ya cubiertos en SYSCALLS (arriba)

---

#### 3. `fprintf()` - Escribir formateado

**Ubicación:** `eco_mayusculas.cpp` línea 24
```cpp
::fprintf(stderr, "formato", argumentos);
```

**¿Es SYSCALL?** ⚠️ **Parcialmente**
- Función C de `<cstdio>`
- Internamente usa `write()` (SYSCALL)
- Bufferea el output

---

## 4. TABLA COMPARATIVA COMPLETA

| Función/SYSCALL | Tipo | Archivo | Requiere Kernel | Descripción |
|-----------------|------|---------|-----------------|-------------|
| `pipe()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Crea tuberías |
| `fork()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Crea proceso |
| `dup2()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Redirige descriptores |
| `close()` | SYSCALL | Múltiples | ✅ SÍ | Cierra descriptores |
| `execvp()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Ejecuta programa |
| `_exit()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Termina proceso |
| `kill()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Envía señal |
| `waitpid()` | SYSCALL | Múltiples | ✅ SÍ | Espera proceso |
| `read()` | SYSCALL | ProcesoParInterno.hpp | ✅ SÍ | Lee datos |
| `write()` | SYSCALL | ProcesoParInterno.hpp | ✅ SÍ | Escribe datos |
| `pthread_create()` | SYSCALL | lanzarProcesoPar.cpp | ✅ SÍ | Crea thread |
| `pthread_join()` | SYSCALL | destruirProcesoPar.cpp | ✅ SÍ | Espera thread |
| `getpid()` | SYSCALL | test_proceso_par.cpp | ✅ SÍ | Obtiene PID |
| `getppid()` | SYSCALL | eco_mayusculas.cpp | ✅ SÍ | Obtiene PPID |
| `std::string` | C++ | Múltiples | ❌ NO | Manejo strings |
| `std::atomic` | C++ | ProcesoParInterno.hpp | ❌ NO* | Variables atómicas |
| `std::cout` | C++ | test_proceso_par.cpp | ⚠️ PARCIAL | Output stream |
| `toupper()` | C | eco_mayusculas.cpp | ❌ NO | Convertir mayúscula |
| `fprintf()` | C | eco_mayusculas.cpp | ⚠️ PARCIAL | Output formateado |
| `static_cast` | C++ | Múltiples | ❌ NO | Conversión tipos |
| `new/delete` | C++ | lanzarProcesoPar.cpp | ⚠️ PARCIAL | Memoria dinámica |

---

## 5. DIAGRAMA JERÁRQUICO

```
TU APLICACIÓN (ProcesoPares)
│
├─ SYSCALLS (12)
│  ├─ Procesos
│  │  ├─ fork()
│  │  ├─ execvp()
│  │  ├─ _exit()
│  │  ├─ kill()
│  │  ├─ waitpid()
│  │  ├─ getpid()
│  │  └─ getppid()
│  │
│  ├─ Comunicación (IPC)
│  │  ├─ pipe()
│  │  ├─ read()
│  │  └─ write()
│  │
│  └─ Descriptores
│     └─ close()
│
├─ Hilos (SYSCALLS bajo el hood)
│  ├─ pthread_create()
│  └─ pthread_join()
│
├─ C++ STL
│  ├─ std::string (manejo dinámico)
│  ├─ std::atomic<bool> (sincronización)
│  ├─ std::cout (output)
│  └─ std::this_thread (hilos)
│
└─ C puro
   ├─ toupper() (conversión)
   └─ fprintf() (output)
```

---

## 6. ¿CUÁL ES EL PROPÓSITO DE CADA UNO?

### SYSCALLS: Controlar el Sistema Operativo

```
Necesitas...                    Usas...
├─ Crear proceso nuevo          → fork()
├─ Ejecutar otro programa        → execvp()
├─ Comunicar dos procesos        → pipe() + read() + write()
├─ Redirigir entrada/salida      → dup2()
├─ Esperar a que termine hijo   → waitpid()
├─ Crear hilo nuevo              → pthread_create()
└─ Dormir el proceso             → nanosleep()
```

### FUNCIONES C++: Facilitar programación

```
Necesitas...                    Usas...
├─ Manejo strings dinámicos      → std::string
├─ Variables thread-safe         → std::atomic
├─ Salida formateada             → std::cout, std::cerr
├─ Dormir (sintaxis elegante)   → std::this_thread::sleep_for()
├─ Convertir caracteres          → std::toupper()
└─ Memoria dinámica              → new/delete
```

---

## 7. RESPUESTA A TU PREGUNTA

### ¿ESTOY USANDO SYSCALLS O FUNCIONES C++?

**RESPUESTA: AMBAS**

**Distribución en tu código:**

```
SYSCALLS (core del sistema)
├─ 14 llamadas al sistema
├─ Control total del SO
├─ Donde ocurre la "magia" de IPC
└─ Sin estas, no funcionaría nada

FUNCIONES C++ (facilidades)
├─ std::string (3+ lugares)
├─ std::atomic (3+ lugares)
├─ std::cout (5+ lugares)
├─ std::this_thread (múltiples)
└─ Hacen el código más legible

FUNCIONES C (compatibilidad)
├─ toupper() (conversión)
├─ fprintf() (output a stderr)
└─ Funciones clásicas de C
```

---

## 8. PREGUNTAS QUE PODRÍA HACER EL PROFE

**1. ¿Cuántas llamadas al sistema usas?**
- Respuesta: 14 syscalls (fork, pipe, execvp, read, write, close, dup2, waitpid, kill, _exit, pthread_create, pthread_join, getpid, getppid)

**2. ¿Podrías reemplazar std::string con arrays de C?**
- Respuesta: Sí, pero sería más peligroso (buffer overflows). std::string maneja memoria automáticamente.

**3. ¿Por qué usas std::atomic y no un simple bool?**
- Respuesta: Porque múltiples hilos acceden a la vez. std::atomic evita race conditions sin locks.

**4. ¿read() y write() bloquean o no?**
- Respuesta: Sí, bloquean. read() espera si no hay datos. write() espera si la pipe está llena.

**5. ¿Qué pasa si llamas write() pero la pipe está llena?**
- Respuesta: write() retorna < bytes solicitados. Por eso usamos escribirTodo() en loop.

**6. ¿Podrías hacer esto sin threads?**
- Respuesta: Sí, con select() o epoll() (event-driven), pero threads es más simple.

**7. ¿Cuál es la diferencia entre fork() + execvp() vs simplemente crear un proceso nuevo?**
- Respuesta: fork() copia el proceso actual (heredando pipes), execvp() lo reemplaza con otro programa.

**8. ¿new/delete son syscalls?**
- Respuesta: No directamente, pero internamente usan brk() o mmap() que sí lo son.

---

## CONCLUSIÓN

Tu proyecto es un **buen ejemplo de mezcla equilibrada**:

- ✅ Usa SYSCALLS directamente donde es necesario (procesos, pipes, threads)
- ✅ Usa C++ STL para facilitar coding (strings, atomics, streams)
- ✅ Combina ambos de forma segura (no hay memory leaks, thread-safe)
- ✅ Demuestra conocimiento de ambos mundos (bajo nivel + alto nivel)
