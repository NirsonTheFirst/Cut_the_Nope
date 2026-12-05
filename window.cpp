#include "window.h"

#include "assets.h"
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

int runGame(const char* executable)
{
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

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (event->is<sf::Event::Resized>()) {
                resizeView(window);
            } else if (input.handle(*event, window, state)) {
                accumulator = 0;
                clock.restart();
            }
        }
        if (!window.isOpen()) break;
        input.finishFrame();

        const double elapsed = std::min<double>(clock.restart().asSeconds(), maximumFrameTime);
        if (state.running) accumulator += elapsed;

        //run the physics at 240 hz even though we draw at 60 fps
        while (state.running && accumulator >= rope::timeStep) {
            state.advance();
            accumulator -= rope::timeStep;
        }

        window.clear(view::background);
        view::Painter painter(window, assets);
        view::drawScene(painter, state.scene);
        view::drawHud(painter, state, input.hovered(window));
        window.display();
    }
    return 0;
}
