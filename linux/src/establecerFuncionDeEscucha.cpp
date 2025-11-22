#include "ProcesoParInterno.hpp"

extern "C" Estado_t establecerFuncionDeEscucha(ProcesoPar_t *procesoPar,
                                                Estado_t (*f)(const char*, int)) {
    if (!procesoPar) {
        return E_PAR_INVALIDO;
    }

    ProcesoPar* pp = procesoPar;
    pp->callback = f;
    return E_OK;
}
