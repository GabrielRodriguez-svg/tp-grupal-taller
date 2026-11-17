#include "lobby/lobby.h"

#include <QMessageBox>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "lobby/pages/connect_page.h"
#include "lobby/pages/game_list_page.h"
#include "lobby/pages/load_game_page.h"
#include "lobby/pages/main_menu_page.h"
#include "lobby/pages/new_game_page.h"
#include "lobby/widgets/code_overlay.h"

QString Lobby::status_message(LobbyStatus status) {
    switch (status) {
        case LobbyStatus::SUCCESS:
            return "La operacion se realizo correctamente.";
        case LobbyStatus::INVALID_CODE:
            return "El codigo no corresponde a ninguna partida.";
        case LobbyStatus::GAME_FULL:
            return "La partida esta llena.";
        case LobbyStatus::NAME_TAKEN:
            return "Ya hay un personaje con ese nombre en la partida.";
        case LobbyStatus::GAME_NOT_FOUND:
            return "No se encontro la partida.";
        case LobbyStatus::PLAYER_NOT_FOUND:
            return "No se encontro tu personaje en esa partida.";
        case LobbyStatus::PLAYER_ALREADY_CONNECTED:
            return "Ese personaje ya esta conectado.";
        case LobbyStatus::MAP_NOT_FOUND:
            return "El mapa elegido ya no existe.";
        case LobbyStatus::INVALID_DATA:
            return "Los datos ingresados no son validos.";
        case LobbyStatus::INVALID_OPERATION:
            return "Error interno: el servidor no reconocio la operacion.";
    }
    return QString("Error desconocido del servidor (codigo %1).").arg(static_cast<int>(status));
}

Lobby::Lobby():
        connection(),
        character_renderer(),
        frame(),
        code_overlay(new CodeOverlay(&frame)),
        connect_page(new ConnectPage()),
        main_menu(new MainMenuPage()),
        new_game_page(new NewGamePage()),
        game_list_page(new GameListPage()),
        load_game_page(new LoadGamePage(character_renderer)),
        character_page(new CharacterPage(character_renderer)),
        character_mode(CharacterMode::NEW_GAME),
        pending_code(),
        saved_games(),
        connect_task() {
    frame.add_page(connect_page);
    frame.add_page(main_menu);
    frame.add_page(new_game_page);
    frame.add_page(game_list_page);
    frame.add_page(load_game_page);
    frame.add_page(character_page);

    connect(connect_page, &ConnectPage::connect_requested, this, &Lobby::on_connect_requested);

    connect(main_menu, &MainMenuPage::new_game_requested, this, &Lobby::on_new_game_requested);
    connect(main_menu, &MainMenuPage::load_game_requested, this, &Lobby::on_load_game_requested);
    connect(main_menu, &MainMenuPage::list_games_requested, this, &Lobby::on_list_games_requested);
    connect(main_menu, &MainMenuPage::join_with_code_requested, code_overlay, &CodeOverlay::open);

    connect(new_game_page, &NewGamePage::back_requested, this, &Lobby::on_back_to_menu_requested);
    connect(new_game_page, &NewGamePage::new_game_confirmed, this, &Lobby::on_new_game_confirmed);

    connect(game_list_page, &GameListPage::refresh_requested, this,
            &Lobby::on_list_games_requested);
    connect(game_list_page, &GameListPage::code_submitted, this, [this](const QString& code) {
        character_return_page = game_list_page;
        on_code_submitted(code);
    });
    connect(game_list_page, &GameListPage::back_requested, this, &Lobby::on_back_to_menu_requested);

    connect(load_game_page, &LoadGamePage::load_requested, this, &Lobby::on_load_game_selected);
    connect(load_game_page, &LoadGamePage::back_requested, this, &Lobby::on_back_to_menu_requested);

    connect(code_overlay, &CodeOverlay::code_submitted, this, [this](const QString& code) {
        character_return_page = main_menu;
        on_code_submitted(code);
    });

    connect(character_page, &CharacterPage::character_confirmed, this,
            &Lobby::on_character_confirmed);
    connect(character_page, &CharacterPage::back_requested, this,
            &Lobby::on_character_back_requested);
}

Lobby::~Lobby() {
    if (connect_task) {
        connect_task->join();
    }
}

void Lobby::start() {
    frame.show_page(connect_page);
    frame.showFullScreen();
}

void Lobby::on_connect_requested(const QString& host, const QString& port) {
    if (connect_task) {
        return;
    }
    connect_page->set_busy(true);
    connect_task = std::make_unique<ConnectTask>(host.toStdString(), port.toStdString(), [this]() {
        QMetaObject::invokeMethod(this, &Lobby::on_connect_finished, Qt::QueuedConnection);
    });
    connect_task->start();
}

void Lobby::on_connect_finished() {
    connect_task->join();
    const std::unique_ptr<ConnectTask> task = std::move(connect_task);

    connect_page->set_busy(false);
    if (task->failed()) {
        QMessageBox::critical(&frame, "Error de conexion",
                              QString::fromStdString(task->error_message()));
        return;
    }

    connection = task->take_connection();
    frame.show_page(main_menu);
}

void Lobby::on_new_game_requested() {
    // TODO(server): pedir LIST_MAPS
    const std::vector<MapInfo> maps = {{1, "Granja"}, {2, "Bosque"}, {3, "Playa"}};
    new_game_page->set_maps(maps);
    new_game_page->reset();
    frame.show_page(new_game_page);
}

void Lobby::on_load_game_requested() {
    const std::vector<SavedGame> saved = saved_games.load();
    std::vector<GameInfo> infos;
    for (const SavedGame& game: saved) {
        // TODO(server): reemplazar por LIST_GAMES filtrando por los ids guardados
        // cppcheck-suppress useStlAlgorithm
        infos.push_back({game.game_id, "Partida " + std::to_string(game.game_id), true, 1, 4});
    }
    load_game_page->set_games(saved, infos);
    frame.show_page(load_game_page);
}

void Lobby::on_list_games_requested() {
    // TODO(server): reemplazar por el pedido real al server (LIST_GAMES)
    game_list_page->set_games({{1, "Granja de Pepito", true, 1, 4},
                               {2, "Valle compartido", true, 3, 4},
                               {3, "Partida vieja", true, 0, 4}});
    frame.show_page(game_list_page);
}

void Lobby::on_code_submitted(const QString& code) {
    pending_code = code;
    character_mode = CharacterMode::JOIN_GAME;
    frame.show_page(character_page);
}

void Lobby::on_load_game_selected(GameID game_id) {
    const std::optional<SavedGame> saved = saved_games.find(game_id);
    if (!saved) {
        return;  // la partida ya no esta en el archivo
    }
    // TODO(server): enviar RESUME_GAME con game_id y saved->character_name
    QMessageBox::information(&frame, "Cargar partida",
                             QString("Cargaria la partida %1 con el personaje %2")
                                     .arg(game_id)
                                     .arg(QString::fromStdString(saved->character_name)));
}

void Lobby::on_character_confirmed(const QString& name, const Appearance& appearance) {
    // TEMP: borrar al implementar el protocolo (se guardara con el game_id real del server)
    saved_games.add({1, name.toStdString(), appearance});

    // TODO(server): enviar CREATE_GAME o JOIN_GAME segun character_mode
    QString action = "Crear partida";
    if (character_mode == CharacterMode::NEW_GAME) {
        action += QString("\nPartida: %1\nMapa (id): %2")
                          .arg(pending_game_name)
                          .arg(static_cast<int>(pending_map_id));
    }
    if (character_mode == CharacterMode::JOIN_GAME) {
        action = QString("Unirse con el codigo %1").arg(pending_code);
    }
    QMessageBox::information(
            &frame, "Pendiente",
            QString("%1\nNombre: %2\nPelo %3, accesorio %4, sombrero %5, pantalon %6, remera %7")
                    .arg(action, name)
                    .arg(static_cast<int>(appearance.hair))
                    .arg(static_cast<int>(appearance.accessory))
                    .arg(static_cast<int>(appearance.hat))
                    .arg(static_cast<int>(appearance.pants))
                    .arg(static_cast<int>(appearance.shirt)));
}

void Lobby::on_character_back_requested() {
    frame.show_page(character_return_page != nullptr ? character_return_page : main_menu);
}

void Lobby::on_back_to_menu_requested() { frame.show_page(main_menu); }

void Lobby::on_new_game_confirmed(const QString& game_name, MapID map_id) {
    pending_game_name = game_name;
    pending_map_id = map_id;
    character_mode = CharacterMode::NEW_GAME;
    character_return_page = new_game_page;
    frame.show_page(character_page);
}
