#pragma once

#include <cstddef>
#include <memory>

namespace Gdiplus { class Bitmap; }

namespace view {

class Assets {
public:
    enum Sprite : std::size_t {
        backdrop, wall, floor, platform, candy, characterIdle, characterHappy, ropeTile, anchor, count
    };

    Assets();
    ~Assets();
    bool ready() const;
    Gdiplus::Bitmap* get(Sprite sprite) const;

private:
    struct Data;
    std::unique_ptr<Data> data_;
};

}
