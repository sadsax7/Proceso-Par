#include <cctype>
#include <cstdint>
#include <unistd.h>
#include <string>
#include <cstdio>

// Helpers locales para este programa
static bool leerTodoLocal(int fd, void* buffer, std::size_t nbytes) {
    std::size_t total = 0;
    char* ptr = static_cast<char*>(buffer);

    while (total < nbytes) {
        ssize_t leidos = ::read(fd, ptr + total, nbytes - total);
        if (leidos <= 0) {
            return false; // error o EOF
        }
        total += static_cast<std::size_t>(leidos);
    }
    return true;
}

static bool escribirTodoLocal(int fd, const void* buffer, std::size_t nbytes) {
    std::size_t total = 0;
    const char* ptr = static_cast<const char*>(buffer);

    while (total < nbytes) {
        ssize_t escritos = ::write(fd, ptr + total, nbytes - total);
        if (escritos <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(escritos);
    }
    return true;
}

int main() {
    pid_t pid_hijo = ::getpid();
    pid_t pid_padre = ::getppid();

    ::fprintf(stderr, "----------------------------------------------\n");
    ::fprintf(stderr, " [Hijo pid=%d, ppid=%d] eco_mayusculas listo (lee stdin, responde stdout)\n",
              static_cast<int>(pid_hijo), static_cast<int>(pid_padre));
    ::fprintf(stderr, "----------------------------------------------\n");

    std::uint32_t contador = 0;
    while (true) {
        std::uint32_t longitud = 0;

        // Leer longitud; si falla, asumimos EOF y salimos
        if (!leerTodoLocal(STDIN_FILENO, &longitud, sizeof(longitud))) {
            break;
        }

        if (longitud == 0) {
            continue;
        }

        ++contador;
        std::string msg(longitud, '\0');

        if (!leerTodoLocal(STDIN_FILENO, msg.data(), longitud)) {
            break;
        }

        // Convertir a mayúsculas
        for (char& c : msg) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }

        ::fprintf(stderr, " [Hijo pid=%d][msg #%u] Recibido (%u bytes) -> \"%s\" -> enviando en MAYUSCULAS\n",
                  static_cast<int>(pid_hijo), contador, longitud, msg.c_str());

        // Devolver longitud + mensaje
        if (!escribirTodoLocal(STDOUT_FILENO, &longitud, sizeof(longitud))) {
            break;
        }
        if (!escribirTodoLocal(STDOUT_FILENO, msg.data(), longitud)) {
            break;
        }
    }

    return 0;
}
