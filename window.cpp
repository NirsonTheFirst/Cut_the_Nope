#include "window.h"

#include "assets.h"
#include "debug.h"
#include "frame.h"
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

constexpr auto minimumFrameTime = sf::microseconds(2000);
constexpr auto frameTimeWithoutVsync = sf::microseconds(8333);
constexpr auto hiddenFrameTime = sf::milliseconds(16);

double milliseconds(sf::Time time)
{
    return time.asMicroseconds() / 1000.0;
}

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
    bool vsync = true;
    window.setVerticalSyncEnabled(vsync);
    window.setKeyRepeatEnabled(false);

    game::State state;
    sf::Clock clock;
    game::Frame frame;
    game::Input input;
    view::Debug debug;
    view::FrameStats stats;
    view::SliderPanel sliders;

    while (window.isOpen()) {
        const sf::Clock frameClock;
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (event->is<sf::Event::Resized>()) {
                resizeView(window);
                sliders.invalidate();
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::F3) {
                    stats.toggle();
                    continue;
                }
                if (key->code == sf::Keyboard::Key::F4) {
                    vsync = !vsync;
                    window.setVerticalSyncEnabled(vsync);
                    stats.reset();
                    continue;
                }
            }
            if (debug.handle(*event, window)) {
                if (event->is<sf::Event::MouseButtonPressed>()) input.cancelDrag();
                continue;
            }
            if (input.handle(*event, window, state, frame.blend())) {
                sliders.invalidate();
                //drop the old frame time after a game action
                frame.reset();
                clock.restart();
            }
        }
        if (!window.isOpen()) break;
        input.finishFrame();

        //wait while the viewport is too small to draw
        if (!view::hasViewport(window)) {
            sf::sleep(hiddenFrameTime);
            clock.restart();
            continue;
        }
        const double elapsed = clock.restart().asMicroseconds() / 1000000.0;
        const auto physicsStart = frameClock.getElapsedTime();
        frame.advance(state, elapsed);

        const auto drawStart = frameClock.getElapsedTime();
        window.clear(view::background);
        view::Painter painter(window, assets);
        view::drawScene(painter, state.scene(), frame.blend());
        sliders.draw(window, painter, assets, state.scene());
        view::drawHud(painter, state, input.hovered(window));
        debug.draw(window, painter, state.scene(), frame.blend());
        stats.draw(painter, vsync);
        const auto presentStart = frameClock.getElapsedTime();
        window.display();
        const auto presentEnd = frameClock.getElapsedTime();
        //cap unsynced frames without adding the sleep to the present measurement
        const auto delay = (vsync ? minimumFrameTime : frameTimeWithoutVsync) - presentEnd;
        if (delay > sf::Time::Zero) sf::sleep(delay);
        stats.record({milliseconds(frameClock.getElapsedTime()), milliseconds(drawStart - physicsStart),
            milliseconds(presentStart - drawStart), milliseconds(presentEnd - presentStart)});
    }
    return 0;
}
