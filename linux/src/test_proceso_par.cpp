#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <unistd.h>

#include "ProcesoPar.h"

// Callback que se dispara cuando el hijo responde
extern "C" Estado_t callback(const char* msg, int len) {
    std::string s(msg, msg + len);
    std::cout << "[Callback] Recibido: " << s << std::endl;
    return E_OK;
}

int main() {
    ProcesoPar_t* pp = nullptr;

    constexpr int delay_s = 2; // pausa breve para apreciar el flujo
    pid_t pid_padre = ::getpid();

    std::cout << "==============================================\n";
    std::cout << "  Biblioteca de Procesos Par - Demo (Linux)\n";
    std::cout << "  Proceso A (padre PID=" << pid_padre << ") <-> Proceso B (hijo)\n";
    std::cout << "==============================================\n\n";
    
    std::cout << "----- Creación -----\n";
    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    std::cout << "[Padre] Creando proceso par (fork + exec) -> ./eco_mayusculas\n";
    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    
    const char* args[] = {
        const_cast<char*>("eco_mayusculas"), // argv[0]
        nullptr
    };
    
    Estado_t st = lanzarProcesoPar("./eco_mayusculas", args, &pp); // lanzar proceso par
    if (st != E_OK || pp == nullptr) {
        std::cerr << "Error al lanzar proceso par, estado = " << st << "\n";
        return 1;
    }
    
    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    std::cout << "[Padre] Proceso par listo. Registrando callback de escucha.\n";
    establecerFuncionDeEscucha(pp, callback); // registrar callback en pp

    std::cout << "\n----- Envío -----\n";
    std::string m1 = "hola mundo";
    std::string m2 = "esto es una prueba";

    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    std::cout << "[Padre][msg #1] Enviando -> \"" << m1 << "\"\n";
    std::cout << "[Padre] Esperando respuestas del Proceso B...\n";
    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    enviarMensajeProcesoPar(pp, m1.data(), static_cast<int>(m1.size())); // enviar m1

    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    std::cout << "[Padre][msg #2] Enviando -> \"" << m2 << "\"\n";
    std::this_thread::sleep_for(std::chrono::seconds(delay_s));
    std::cout << "[Padre] Esperando respuestas del Proceso B...\n";
    enviarMensajeProcesoPar(pp, m2.data(), static_cast<int>(m2.size()));  // enviar m2

    std::this_thread::sleep_for(std::chrono::seconds(1)); // Dar tiempo a que el hilo reciba

    std::cout << "\n----- Cierre -----\n";
    std::cout << "[Padre] Finalizando proceso par y cerrando comunicación.\n";
    destruirProcesoPar(pp);

    std::cout << "[Padre] Demo completada.\n";
    return 0;
}
