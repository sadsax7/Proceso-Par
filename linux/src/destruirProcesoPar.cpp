#include "ProcesoParInterno.hpp"

#include <sys/wait.h>

extern "C" Estado_t destruirProcesoPar(ProcesoPar_t *procesoPar)
{
    if (!procesoPar)
    {
        return E_PAR_INVALIDO;
    }

    ProcesoPar *pp = procesoPar;

    // Marcamos como inactivo para que el hilo salga de su bucle.
    bool ya_inactivo = !pp->activo.exchange(false);

    // Cerramos los descriptores de archivo.
    if (pp->fd_lectura >= 0)
    {
        ::close(pp->fd_lectura);
        pp->fd_lectura = -1;
    }
    if (pp->fd_escritura >= 0)
    {
        ::close(pp->fd_escritura);
        pp->fd_escritura = -1;
    }

    // Esperamos al proceso hijo (si sigue existiendo).
    if (pp->pid > 0)
    {
        ::waitpid(pp->pid, nullptr, 0);
        pp->pid = -1;
    }

    // Si el hilo estaba activo, lo unimos.
    if (!ya_inactivo)
    {
        ::pthread_join(pp->hilo_escucha, nullptr);
    }

    delete pp;
    return E_OK;
}
