#include "lobby/lobby.h"

#include <QApplication>
#include <QMessageBox>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "game/game.h"
#include "lobby/pages/connect_page.h"
#include "lobby/pages/game_list_page.h"
#include "lobby/pages/load_game_page.h"
#include "lobby/pages/main_menu_page.h"
#include "lobby/pages/new_game_page.h"
#include "lobby/pages/settings_page.h"
#include "lobby/widgets/code_overlay.h"
#include "lobby/widgets/image_button.h"

QString Lobby::status_message(LobbyStatus status) {
    switch (status) {
        case LobbyStatus::SUCCESS:
            return "La operación se realizó correctamente.";
        case LobbyStatus::INVALID_CODE:
            return "El código no corresponde a ninguna partida.";
        case LobbyStatus::GAME_FULL:
            return "La partida está llena.";
        case LobbyStatus::NAME_TAKEN:
            return "Ya hay un personaje con ese nombre en la partida.";
        case LobbyStatus::GAME_NOT_FOUND:
            return "No se encontró la partida.";
        case LobbyStatus::PLAYER_NOT_FOUND:
            return "No se encontró tu personaje en esa partida.";
        case LobbyStatus::PLAYER_ALREADY_CONNECTED:
            return "Ese personaje ya está conectado.";
        case LobbyStatus::MAP_NOT_FOUND:
            return "El mapa elegido ya no existe.";
        case LobbyStatus::INVALID_DATA:
            return "Los datos ingresados no son válidos.";
        case LobbyStatus::INVALID_OPERATION:
            return "Error interno: el servidor no reconoció la operación.";
    }
    return QString("Error desconocido del servidor (código %1).").arg(static_cast<int>(status));
}

Lobby::Lobby():
        connection(),
        character_renderer(),
        frame(),
        code_overlay(new CodeOverlay(&frame)),
        settings_page(new SettingsPage()),
        connect_page(new ConnectPage()),
        main_menu(new MainMenuPage()),
        new_game_page(new NewGamePage()),
        game_list_page(new GameListPage()),
        load_game_page(new LoadGamePage(character_renderer)),
        character_page(new CharacterPage(character_renderer)),
        character_mode(CharacterMode::NEW_GAME),
        pending_code(),
        saved_games(),
        task() {
    frame.add_page(connect_page);
    frame.add_page(main_menu);
    frame.add_page(new_game_page);
    frame.add_page(game_list_page);
    frame.add_page(load_game_page);
    frame.add_page(character_page);
    frame.add_page(settings_page);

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

    connect(&frame, &LobbyFrame::settings_requested, this, &Lobby::on_settings_requested);
    connect(settings_page, &SettingsPage::back_requested, this, &Lobby::on_settings_back_requested);
    connect(settings_page, &SettingsPage::music_volume_changed, this,
            [this](int percent) { audio.set_music_volume(percent); });
    connect(settings_page, &SettingsPage::effects_volume_changed, this,
            [this](int percent) { audio.set_effects_volume(percent); });
    connect(settings_page, &SettingsPage::effects_volume_released, this,
            [this]() { audio.play_click(); });
}

Lobby::~Lobby() {
    if (task) {
        task->join();
    }
}

void Lobby::start() {
    audio.play_lobby_music();

    for (ImageButton* button: frame.findChildren<ImageButton*>()) {
        connect(button, &ImageButton::clicked, this, [this]() { audio.play_click(); });
        connect(&frame, &LobbyFrame::mute_toggled, this,
                [this](bool muted) { audio.set_muted(muted); });
    }

    frame.show_page(connect_page);
    frame.show();
}

void Lobby::run_async(std::function<void()> work, std::function<void()> on_success) {
    if (task) {
        return;
    }
    task_done = std::move(on_success);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    task = std::make_unique<AsyncTask>(std::move(work), [this]() {
        QMetaObject::invokeMethod(this, &Lobby::on_task_finished, Qt::QueuedConnection);
    });
    task->start();
}

void Lobby::on_task_finished() {
    task->join();
    const std::unique_ptr<AsyncTask> finished = std::move(task);
    const std::function<void()> done = std::move(task_done);

    QApplication::restoreOverrideCursor();
    connect_page->set_busy(false);

    if (finished->failed()) {
        QMessageBox::critical(&frame, "Error de conexion",
                              QString::fromStdString(finished->error_message()));
        if (connection) {
            connection.reset();
            frame.show_page(connect_page);
        }
        return;
    }
    done();
}

void Lobby::on_connect_requested(const QString& host, const QString& port) {
    host_name = host.toStdString();
    service = port.toStdString();

    connect_page->set_busy(true);
    connect_to_server();
}

void Lobby::connect_to_server() {
    const auto created = std::make_shared<std::unique_ptr<Connection>>();

    run_async(
            [host = host_name, port = service, created]() {
                *created = std::make_unique<Connection>(Socket(host.c_str(), port.c_str()));
            },
            [this, created]() {
                connection = std::move(*created);
                frame.show_page(main_menu);
            });
}

void Lobby::reconnect() {
    connect_page->set_busy(true);
    frame.show_page(connect_page);
    connect_to_server();
}

void Lobby::on_new_game_requested() {
    Connection* conn = connection.get();
    const auto maps = std::make_shared<std::vector<MapInfo>>();

    run_async([conn, maps]() { *maps = conn->list_maps(); },
              [this, maps]() {
                  new_game_page->set_maps(*maps);
                  new_game_page->reset();
                  frame.show_page(new_game_page);
              });
}

void Lobby::on_load_game_requested() {
    Connection* conn = connection.get();
    const std::vector<SavedGame> saved = saved_games.load();
    const auto games = std::make_shared<std::vector<GameInfo>>();

    run_async([conn, games]() { *games = conn->list_games(); },
              [this, saved, games]() {
                  load_game_page->set_games(saved, *games);
                  frame.show_page(load_game_page);
              });
}

void Lobby::on_list_games_requested() {
    Connection* conn = connection.get();
    const auto games = std::make_shared<std::vector<GameInfo>>();

    run_async([conn, games]() { *games = conn->list_games(); },
              [this, games]() {
                  game_list_page->set_games(*games);
                  frame.show_page(game_list_page);
              });
}

void Lobby::on_code_submitted(const QString& code) {
    Connection* conn = connection.get();
    const std::string code_text = code.toStdString();
    const auto status = std::make_shared<LobbyStatus>(LobbyStatus::SUCCESS);

    run_async([conn, code_text, status]() { *status = conn->check_code(code_text); },
              [this, code, status]() {
                  if (*status != LobbyStatus::SUCCESS) {
                      QMessageBox::warning(&frame, "No se pudo unir a la partida",
                                           status_message(*status));
                      return;
                  }
                  pending_code = code;
                  character_mode = CharacterMode::JOIN_GAME;
                  frame.show_page(character_page);
              });
}

void Lobby::on_load_game_selected(GameID game_id) {
    const std::optional<SavedGame> saved = saved_games.find(game_id);
    if (!saved) {
        return;
    }
    player_appearance = saved->appearance;

    Connection* conn = connection.get();
    const ResumeRequestDTO request(game_id, saved->character_name);
    const auto status = std::make_shared<LobbyStatus>(LobbyStatus::SUCCESS);

    run_async([conn, request, status]() { *status = conn->resume_game(request); },
              [this, status, game_id]() {
                  const bool stale = *status == LobbyStatus::GAME_NOT_FOUND ||
                                     *status == LobbyStatus::PLAYER_NOT_FOUND;
                  if (stale) {
                      saved_games.remove(game_id);
                  }
                  enter_game(*status, game_id);
                  if (stale) {
                      on_load_game_requested();
                  }
              });
}

void Lobby::on_character_confirmed(const QString& name, const Appearance& appearance) {
    player_appearance = appearance;

    Connection* conn = connection.get();
    const auto result = std::make_shared<EnterResult>();

    std::function<void()> work;
    if (character_mode == CharacterMode::NEW_GAME) {
        const CreateRequestDTO request(pending_game_name.toStdString(), name.toStdString(),
                                       MapID(pending_map_id), to_dto(appearance));
        work = [conn, request, result]() {
            result->status = conn->create_game(request, result->game_id);
        };
    } else {
        const JoinRequestDTO request(pending_code.toStdString(), name.toStdString(),
                                     to_dto(appearance));
        work = [conn, request, result]() {
            result->status = conn->join_game(request, result->game_id);
        };
    }

    run_async(std::move(work), [this, result, name, appearance]() {
        if (result->status == LobbyStatus::SUCCESS) {
            saved_games.add({result->game_id, name.toStdString(), appearance});
        }
        enter_game(result->status, result->game_id);
    });
}

void Lobby::enter_game(LobbyStatus status, GameID game_id) {
    if (status != LobbyStatus::SUCCESS) {
        QMessageBox::warning(&frame, "No se pudo entrar a la partida", status_message(status));
        return;
    }

    // TODO(game): connection->start()

    audio.stop_music();
    frame.hide();
    try {
        Game game(character_renderer, player_appearance, audio);
        game.run();
    } catch (const std::exception& e) {
        QMessageBox::critical(&frame, "Error", QString::fromStdString(e.what()));
    }
    frame.show();
    audio.play_lobby_music();
    connection.reset();
    QMetaObject::invokeMethod(this, &Lobby::reconnect, Qt::QueuedConnection);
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

void Lobby::on_settings_requested() {
    if (frame.current_page() == settings_page) {
        return;
    }
    settings_return_page = frame.current_page();
    settings_page->set_volumes(audio.music_volume(), audio.effects_volume());
    frame.show_page(settings_page);
}

void Lobby::on_settings_back_requested() { frame.show_page(settings_return_page); }
