#include "server.h"

#include <exception>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "common/socket.h"

constexpr std::string_view END_INPUT = "q";

Server::Server(const std::string& port):
        input(),
        printer(),
        json_manager(),
        map_loader(json_manager, printer),
        maps_loader(std::filesystem::path(TALLER_DATA_DIR) / "maps", map_loader),
        catalog(std::move(maps_loader.load())),
        toml_loader(std::filesystem::path(TALLER_CONFIG_DIR) / "config.toml", printer),
        monitor(catalog, toml_loader),
        acceptor(Socket(port.c_str()), catalog, monitor) {}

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
