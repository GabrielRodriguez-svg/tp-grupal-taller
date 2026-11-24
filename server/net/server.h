#ifndef __SERVER_H__
#define __SERVER_H__


#include <string>
#include <utility>

#include "../../common/input.h"
#include "../../common/loader/toml_loader.h"
#include "../../common/printer.h"
#include "../../common/queue.h"
// #include "../commands/command_factory.h"
#include "../game/games_monitor.h"
#include "../game/map/load_maps.h"
#include "../game/map_catalog.h"

#include "acceptor.h"
#include "server_protocol.h"


class Server {
private:
    Input input;
    Printer printer;
    JsonManager json_manager;
    MapLoader map_loader;
    MapsLoader maps_loader;
    MapCatalog catalog;
    // CommandFactory factory;
    TomlLoader toml_loader;
    GamesMonitor monitor;
    Acceptor acceptor;

public:
    explicit Server(const std::string& port);

    void run();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    Server(Server&&) = delete;
    Server& operator=(Server&&) = delete;

    ~Server() = default;
};

#endif  // __SERVER_H__
