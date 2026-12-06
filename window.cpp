#include "window.h"

#include "assets.h"
#include "debug.h"
#include "hud.h"
#include "input.h"
#include "layout.h"
#include "painter.h"
#include "scene.h"
#include "state.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <filesystem>
#include <iostream>

namespace {

constexpr unsigned frameLimit = 60;
constexpr double maximumFrameTime = 0.05;

void resizeView(sf::RenderWindow& window)
{
    const auto [width, height] = window.getSize();
    if (width == 0 || height == 0) return;

    //use the same scale on both axes to keep the scene shape
    const float scale = std::min(static_cast<float>(width) / view::width,
        static_cast<float>(height) / view::height);
    const sf::Vector2f size{view::width * scale / width, view::height * scale / height};
    sf::View camera(sf::FloatRect({0.f, 0.f}, {view::width, view::height}));
    camera.setViewport({{(1.f - size.x) / 2.f, (1.f - size.y) / 2.f}, size});
    window.setView(camera);
}

}

int runGame(const std::filesystem::path& executable)
{
    //look for assets next to the executable
    const auto folder = std::filesystem::absolute(executable).parent_path() / "assets";
    sf::RenderWindow window(sf::VideoMode({view::width, view::height}), "Cut the Nope");
    view::Assets assets;
    if (!assets.load(folder)) {
        std::cerr << "Could not load the game assets from " << folder << '\n';
        return 1;
    }

    resizeView(window);
    window.setFramerateLimit(frameLimit);
    window.setKeyRepeatEnabled(false);

    game::State state;
    sf::Clock clock;
    double accumulator = 0;
    game::Input input;
    view::Debug debug;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (event->is<sf::Event::Resized>()) {
                resizeView(window);
            }
            if (!debug.handle(*event, window) && input.handle(*event, window, state)) {
                //drop the old frame time after a game action
                accumulator = 0;
                clock.restart();
            }
        }
        if (!window.isOpen()) break;
        input.finishFrame();

        const double elapsed = std::min<double>(clock.restart().asSeconds(), maximumFrameTime);
        if (state.running()) accumulator += elapsed;

        //use fixed steps for physics even when the frame time changes
        while (state.running() && accumulator >= rope::timeStep) {
            state.advance();
            accumulator -= rope::timeStep;
        }

        window.clear(view::background);
        view::Painter painter(window, assets);
        view::drawScene(painter, state.scene());
        view::drawHud(painter, state, input.hovered(window));
        debug.draw(window, painter, state.scene());
        window.display();
    }
    return 0;
}
