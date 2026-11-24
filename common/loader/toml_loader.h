#ifndef __TOML_LOADER_H__
#define __TOML_LOADER_H__

#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <utility>

#include <toml++/impl/parse_error.hpp>
#include <toml++/impl/parser.hpp>
#include <toml++/toml.hpp>


// #include "../../server/game/prices.h"
#include "../constants.h"
#include "../printer.h"

#include "enemies_config.h"
#include "game_config.h"
#include "loader_constants.h"
#include "player_config.h"
#include "prices_config.h"
#include "quality_config.h"
#include "trap_config.h"


template <typename Enum>
struct PriceEntry {
    Enum type;
    std::string_view key;
    uint16_t default_price;
};


class TomlLoader {
private:
    toml::table tbl;
    Printer& printer;

    // lee un valor numérico; si es 0 avisa por stderr y devuelve el default
    template <typename T>
    T read_positive(const toml::node_view<const toml::node>& node, T default_value,
                    const std::string& description) const;

    // carga una sección de [prices.*] completa
    template <typename Enum>
    std::map<Enum, PriceConfig> load_prices(std::string_view section,
                                            std::initializer_list<PriceEntry<Enum>> entries) const;

public:
    // recibe el path al config.toml, y carga todo en una tabla interna
    explicit TomlLoader(const std::filesystem::path& path, Printer& printer);

    // retorna la configuración a la hora de crear partidas.
    // velocidad del día y maxima cantidad de jugadores.
    GameConfig get_game_config() const;

    // retorna la configutación de el jugador.
    PlayerConfig get_player_config() const;

    // retorna la configuración de todos los enemigos.
    EnemiesConfig get_enemies_config() const;

    // retorna la configuracion de las 2 trampas disponibles únicamente
    // el daño de los pinches y el lanzallamas.
    TrapConfig get_traps_config() const;

    // retorna la configutación de calidad, que contiene los valores de
    // multiplicador de cada calidad.
    QualityConfig get_quality_config() const;

    // retorna la configuración de todos los precios del juego.
    PricesConfig get_table_prices() const;
};

#endif  // __TOML_LODER_H__
