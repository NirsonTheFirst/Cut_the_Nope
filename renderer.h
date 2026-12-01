#pragma once

#include <windows.h>

#include "rope.h"
#include "assets.h"

namespace game { enum class Action; struct State; }

class FrameRenderer {
public:
    bool ready() const { return assets_.ready(); }
    void paint(HWND hwnd, HDC output, const game::State& state, game::Action hovered);

private:
    class FrameBuffer {
    public:
        ~FrameBuffer();
        bool matches(int width, int height) const;
        HDC prepare(HDC output, int width, int height);

    private:
        HDC dc_ = nullptr;
        HBITMAP bitmap_ = nullptr;
        HGDIOBJ original_ = nullptr;
        int width_ = 0;
        int height_ = 0;
    };

    view::Assets assets_;
    FrameBuffer buffer_;
    FrameBuffer backdrop_;
};

rope::Vec pointerPosition(HWND hwnd, LPARAM position);
