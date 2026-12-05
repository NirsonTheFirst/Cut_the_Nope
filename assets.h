#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <array>
#include <filesystem>

namespace view {

class Assets {
public:
    enum Sprite {
        backdrop, wall, platform, candy, characterIdle, characterOpen, ropeTile, anchor, count
    };

    bool load(const std::filesystem::path& folder);
    const sf::Texture& get(Sprite sprite) const { return textures[sprite]; }
    const sf::Font& font() const { return textFont; }

private:
    std::array<sf::Texture, count> textures;
    sf::Font textFont;
};

}
