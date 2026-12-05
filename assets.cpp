#include "assets.h"

namespace view {
namespace {

constexpr std::array<const char*, Assets::count> files{
    "background-cardboard.png",
    "wall.png",
    "platform.png",
    "candy.png",
    "character-idle.png",
    "character-open.png",
    "rope-green.png",
    "anchor.png"
};

}

bool Assets::load(const std::filesystem::path& folder)
{
    //load textures in the same order as the sprite list
    for (std::size_t i = 0; i < files.size(); ++i) {
        if (!textures[i].loadFromFile(folder / files[i])) return false;
        textures[i].setSmooth(true);
    }
    if (!textFont.openFromFile(folder / "tuffy.ttf")) return false;
    textFont.setSmooth(false);
    return true;
}

}
