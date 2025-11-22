#include "ProcesoParInterno.hpp"

#include <new>      // std::nothrow
#include <signal.h> // kill
#include <sys/wait.h>

extern "C" Estado_t lanzarProcesoPar(const char *nombreArchivoEjecutable,
                                     const char **listaLineaComando,
                                     ProcesoPar_t **procesoPar)
{
    if (!nombreArchivoEjecutable || !listaLineaComando || !procesoPar)
    {
        return E_PAR_INVALIDO;
    }

    int pipe_padre_hijo[2]; // Padre escribe, hijo lee (STDIN del hijo)
    int pipe_hijo_padre[2]; // Hijo escribe, padre lee (STDOUT del hijo)

    if (::pipe(pipe_padre_hijo) == -1)
    {
        return E_ERROR_SISTEMA;
    }
    if (::pipe(pipe_hijo_padre) == -1)
    {
        ::close(pipe_padre_hijo[0]);
        ::close(pipe_padre_hijo[1]);
        return E_ERROR_SISTEMA;
    }

    pid_t pid = ::fork();
    if (pid < 0)
    {
        // Error en fork
        ::close(pipe_padre_hijo[0]);
        ::close(pipe_padre_hijo[1]);
        ::close(pipe_hijo_padre[0]);
        ::close(pipe_hijo_padre[1]);
        return E_ERROR_SISTEMA;
    }

    if (pid == 0)
    {
        // ====== Proceso hijo ======
        ::dup2(pipe_padre_hijo[0], STDIN_FILENO);
        ::dup2(pipe_hijo_padre[1], STDOUT_FILENO);

        ::close(pipe_padre_hijo[0]);
        ::close(pipe_padre_hijo[1]);
        ::close(pipe_hijo_padre[0]);
        ::close(pipe_hijo_padre[1]);

        // listaLineaComando debe venir terminada en NULL
        char *const *argv = const_cast<char *const *>(listaLineaComando);
        ::execvp(nombreArchivoEjecutable, argv);

        // Si execvp retorna, hubo error.
        _exit(127);
    }

    // ====== Proceso padre ======
    ::close(pipe_padre_hijo[0]); // no lee desde aquí
    ::close(pipe_hijo_padre[1]); // no escribe desde aquí

    ProcesoPar *pp = new (std::nothrow) ProcesoPar;
    if (!pp)
    {
        ::close(pipe_padre_hijo[1]);
        ::close(pipe_hijo_padre[0]);
        ::kill(pid, SIGTERM);
        ::waitpid(pid, nullptr, 0);
        return E_ERROR_MEMORIA;
    }

    pp->pid = pid;
    pp->fd_escritura = pipe_padre_hijo[1];
    pp->fd_lectura = pipe_hijo_padre[0];
    pp->callback = nullptr;
    pp->activo.store(true);

    int rc = ::pthread_create(&pp->hilo_escucha, nullptr, hiloEscucha, pp);
    if (rc != 0)
    {
        pp->activo.store(false);
        ::close(pp->fd_escritura);
        ::close(pp->fd_lectura);
        delete pp;
        ::kill(pid, SIGTERM);
        ::waitpid(pid, nullptr, 0);
        return E_ERROR_SISTEMA;
    }

    *procesoPar = pp;
    return E_OK;
}
