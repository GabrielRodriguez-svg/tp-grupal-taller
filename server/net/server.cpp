#include "server.h"

#include "acceptor.h"

Server::Server(const std::string& port):
        input(),
        printer(),
        monitor(),
        factory(),
        acceptor(Socket(port.c_str()), monitor, factory) {}

constexpr std::string_view END_INPUT = "q";

void Server::run() try {
    acceptor.start();

    std::string line;
    while (input.get_line(line) and line != END_INPUT) {
        printer.print_stdout("Ingresar 'q' para finalizar el servidor");
    }

} catch (const std::exception& e) {
    printer.print_stderr(e.what());
} catch (...) {
    printer.print_stderr("Ha ocurrido un error inesperado/desconocido\n");
}
