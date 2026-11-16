#include "lobby/lobby.h"

#include <QMessageBox>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "lobby/pages/connect_window.h"
#include "lobby/pages/game_list_window.h"
#include "lobby/pages/load_game_window.h"
#include "lobby/pages/main_menu_window.h"

Lobby::Lobby():
        connection(),
        frame(),
        code_overlay(new CodeOverlay(&frame)),
        connect_page(new ConnectWindow()),
        main_menu(new MainMenuWindow()),
        new_game_page(new NewGameWindow()),
        game_list_page(new GameListWindow()),
        load_game_page(new LoadGameWindow()),
        character_page(new CharacterWindow()),
        character_mode(CharacterWindow::Mode::NEW_GAME),
        pending_code(),
        saved_games(),
        connect_task() {
    frame.add_page(connect_page);
    frame.add_page(main_menu);
    frame.add_page(new_game_page);
    frame.add_page(game_list_page);
    frame.add_page(load_game_page);
    frame.add_page(character_page);

    connect(connect_page, &ConnectWindow::connect_requested, this, &Lobby::on_connect_requested);

    connect(main_menu, &MainMenuWindow::new_game_requested, this, &Lobby::on_new_game_requested);
    connect(main_menu, &MainMenuWindow::load_game_requested, this, &Lobby::on_load_game_requested);
    connect(main_menu, &MainMenuWindow::list_games_requested, this,
            &Lobby::on_list_games_requested);
    connect(main_menu, &MainMenuWindow::join_with_code_requested, code_overlay, &CodeOverlay::open);
    connect(code_overlay, &CodeOverlay::code_submitted, this, &Lobby::on_code_submitted);

    connect(new_game_page, &NewGameWindow::back_requested, this, &Lobby::on_back_to_menu_requested);
    connect(new_game_page, &NewGameWindow::new_game_confirmed, this, &Lobby::on_new_game_confirmed);

    connect(game_list_page, &GameListWindow::refresh_requested, this,
            &Lobby::on_list_games_requested);
    connect(game_list_page, &GameListWindow::code_submitted, this, [this](const QString& code) {
        character_return_page = game_list_page;
        on_code_submitted(code);
    });
    connect(game_list_page, &GameListWindow::back_requested, this,
            &Lobby::on_back_to_menu_requested);

    connect(load_game_page, &LoadGameWindow::load_requested, this, &Lobby::on_load_game_selected);
    connect(load_game_page, &LoadGameWindow::back_requested, this,
            &Lobby::on_back_to_menu_requested);

    connect(code_overlay, &CodeOverlay::code_submitted, this, [this](const QString& code) {
        character_return_page = main_menu;
        on_code_submitted(code);
    });
    connect(character_page, &CharacterWindow::character_confirmed, this,
            &Lobby::on_character_confirmed);
    connect(character_page, &CharacterWindow::back_requested, this,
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
    // TODO (server): pedir LIST_MAPS
    const std::vector<MapInfo> maps = {{1, "Granja"}, {2, "Bosque"}, {3, "Playa"}};
    new_game_page->set_maps(maps);
    new_game_page->reset();
    frame.show_page(new_game_page);
}

void Lobby::on_load_game_requested() {
    std::vector<GameInfo> games;
    for (const SavedGame& saved: saved_games.load()) {
        // falta hacer hydrate: pedir al server los datos actuales de esta partida
        // cppcheck-suppress useStlAlgorithm
        games.push_back({saved.game_id, "Partida " + std::to_string(saved.game_id), 1, 4});
    }
    load_game_page->set_games(games);
    frame.show_page(load_game_page);
}

void Lobby::on_list_games_requested() {
    // TODO (server): reemplazar por el pedido real al server (LIST_GAMES)
    game_list_page->set_games({{1, "Granja de Pepito", true, 1, 4},
                               {2, "Valle compartido", true, 3, 4},
                               {3, "Partida vieja", true, 0, 4}});
    frame.show_page(game_list_page);
}

void Lobby::on_code_submitted(const QString& code) {
    pending_code = code;
    character_mode = CharacterWindow::Mode::JOIN_GAME;
    character_page->set_mode(character_mode);
    frame.show_page(character_page);
}

void Lobby::on_load_game_selected(GameID game_id) {
    // TODO (server): pedirle al server retomar la partida
    QMessageBox::information(&frame, "Cargar partida",
                             QString("Cargaria la partida %1").arg(game_id));
}

void Lobby::on_character_confirmed(const QString& name, const Appearance& appearance) {
    // TODO (server): enviar CREATE_GAME o JOIN_GAME segun character_mode
    QString action = "Crear partida";
    if (character_mode == CharacterWindow::NEW_GAME) {
        action += QString("\nPartida: %1\nMapa (id): %2")
                          .arg(pending_game_name)
                          .arg(static_cast<int>(pending_map_id));
    }
    if (character_mode == CharacterWindow::JOIN_GAME) {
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
    character_mode = CharacterWindow::NEW_GAME;
    character_page->set_mode(character_mode);
    character_return_page = new_game_page;
    frame.show_page(character_page);
}
