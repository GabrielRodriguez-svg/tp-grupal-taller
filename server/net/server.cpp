#include "server.h"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "common/socket.h"

constexpr std::string_view END_INPUT = "q";

namespace {

std::filesystem::path xdg_directory(const char* variable, const char* home_suffix) {
    const char* directory = std::getenv(variable);
    if (directory != nullptr && directory[0] != '\0') {
        return directory;
    }

    const char* home = std::getenv("HOME");
    if (home != nullptr && home[0] != '\0') {
        return std::filesystem::path(home) / home_suffix;
    }

    return {};
}

std::filesystem::path installed_or_relative_path(const char* xdg_variable, const char* home_suffix,
                                                 const std::filesystem::path& relative_path) {
    const auto directory = xdg_directory(xdg_variable, home_suffix);
    if (!directory.empty()) {
        const auto installed_path = directory / TALLER_APP_NAME / relative_path;
        if (std::filesystem::exists(installed_path)) {
            return installed_path;
        }
    }
    return relative_path;
}

}  // namespace

Server::Server(const std::string& port):
        input(),
        printer(),
        json_manager(),
        map_loader(json_manager, printer),
        maps_loader(installed_or_relative_path("XDG_DATA_HOME", ".local/share", "maps"),
                    map_loader),
        catalog(std::move(maps_loader.load())),
        toml_loader(installed_or_relative_path("XDG_CONFIG_HOME", ".config", "config.toml"),
                    printer),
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
