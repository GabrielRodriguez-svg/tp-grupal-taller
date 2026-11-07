#include "server.h"

constexpr std::string_view END_INPUT = "q";
constexpr std::string_view MAPS_DIR = "maps/";

Server::Server(const std::string& port):
        input(),
        printer(),
        json_manager(),
        map_loader(json_manager, printer),
        maps_loader(std::filesystem::path(MAPS_DIR), map_loader),
        catalog(std::move(maps_loader.load())),
        monitor(catalog),
        factory(),
        acceptor(Socket(port.c_str()), catalog, monitor, factory) {}

void Server::run() try {
    acceptor.start();

    std::string line;
    while (input.get_line(line) and line != END_INPUT) {
        printer.stdout("Ingresar 'q' para finalizar el servidor");
    }

} catch (const std::exception& e) {
    printer.stderr(e.what());
} catch (...) {
    printer.stderr("Ha ocurrido un error inesperado/desconocido\n");
}
