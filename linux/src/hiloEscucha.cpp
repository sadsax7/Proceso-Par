#include "ProcesoParInterno.hpp"

#include <string>

// Hilo que corre en el proceso padre y escucha todo lo que envía el proceso hijo
// por la pipe hijo -> padre. Cada mensaje se codifica como:
//   [uint32_t longitud][longitud bytes de datos]

void *hiloEscucha(void *arg)
{
    ProcesoPar *pp = static_cast<ProcesoPar *>(arg);

    while (pp->activo.load())
    {
        uint32_t longitud = 0;
        ssize_t leidos = leerTodo(pp->fd_lectura, &longitud, sizeof(longitud));
        if (leidos <= 0)
        {
            // EOF o error: terminamos el hilo.
            break;
        }
        if (static_cast<size_t>(leidos) != sizeof(longitud))
        {
            // Lectura parcial: no usamos una longitud corrupta.
            break;
        }

        if (longitud == 0)
        {
            // Mensaje vacío, simplemente seguir.
            continue;
        }

        std::string buffer;
        buffer.resize(longitud);

        leidos = leerTodo(pp->fd_lectura, buffer.data(), longitud);
        if (leidos <= 0)
        {
            // EOF o error antes de completar el mensaje.
            break;
        }
        if (static_cast<uint32_t>(leidos) != longitud)
        {
            // Lectura parcial del cuerpo.
            break;
        }

        // Invocar callback si existe.
        auto cb = pp->callback;
        if (cb)
        {
            cb(buffer.data(), static_cast<int>(longitud));
        }
    }

    pp->activo.store(false);
    return nullptr;
}
