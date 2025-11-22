#include "ProcesoParInterno.hpp"

extern "C" Estado_t enviarMensajeProcesoPar(ProcesoPar_t *procesoPar,
                                            const char *mensaje,
                                            int longitud)
{
    if (!procesoPar || !mensaje || longitud < 0)
    {
        return E_PAR_INVALIDO;
    }

    ProcesoPar *pp = procesoPar; // mismo tipo real

    if (!pp->activo.load())
    {
        return E_NO_INICIALIZADO;
    }

    uint32_t len = static_cast<uint32_t>(longitud);

    // Primero enviamos la longitud.
    if (!escribirTodo(pp->fd_escritura, &len, sizeof(len)))
    {
        pp->activo.store(false);
        return E_ERROR_SISTEMA;
    }

    // Luego el mensaje como tal (si hay datos).
    if (longitud > 0)
    {
        if (!escribirTodo(pp->fd_escritura, mensaje, static_cast<size_t>(longitud)))
        {
            pp->activo.store(false);
            return E_ERROR_SISTEMA;
        }
    }

    return E_OK;
}
