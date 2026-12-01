#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include "renderer.h"

#include "scene.h"

#include <algorithm>

namespace {

struct Viewport {
    double x, y, scale;
};

Viewport viewport(HWND hwnd)
{
    RECT client{};
    GetClientRect(hwnd, &client);
    //use one scale so the game keeps its shape when the window changes size
    const double scale = std::min(client.right / static_cast<double>(view::width),
        client.bottom / static_cast<double>(view::height));
    return { (client.right - view::width * scale) / 2.0,
        (client.bottom - view::height * scale) / 2.0, scale > 0.0 ? scale : 1.0 };
}

void configureGraphics(Gdiplus::Graphics& graphics, const Viewport& area)
{
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    graphics.TranslateTransform(static_cast<float>(area.x), static_cast<float>(area.y));
    graphics.ScaleTransform(static_cast<float>(area.scale), static_cast<float>(area.scale));
}

}

FrameRenderer::FrameBuffer::~FrameBuffer()
{
    if (bitmap_) {
        //put the original bitmap back before deleting ours
        SelectObject(dc_, original_);
        DeleteObject(bitmap_);
    }
    if (dc_) DeleteDC(dc_);
}

bool FrameRenderer::FrameBuffer::matches(int width, int height) const
{
    return bitmap_ && width_ == width && height_ == height;
}

HDC FrameRenderer::FrameBuffer::prepare(HDC output, int width, int height)
{
    if (!dc_) dc_ = CreateCompatibleDC(output);
    if (!dc_) return nullptr;
    if (matches(width, height)) return dc_;

    const auto next = CreateCompatibleBitmap(output, width, height);
    if (!next) return nullptr;
    const auto previous = SelectObject(dc_, next);
    if (!previous || previous == HGDI_ERROR) {
        DeleteObject(next);
        return nullptr;
    }
    if (bitmap_) DeleteObject(bitmap_);
    else original_ = previous;
    bitmap_ = next;
    width_ = width;
    height_ = height;
    return dc_;
}

rope::Vec pointerPosition(HWND hwnd, LPARAM position)
{
    //undo the screen offset and scale to get the mouse position in the game
    const auto area = viewport(hwnd);
    return { (static_cast<short>(LOWORD(position)) - area.x) / area.scale,
        (static_cast<short>(HIWORD(position)) - area.y) / area.scale };
}

void FrameRenderer::paint(HWND hwnd, HDC output, const game::State& state, game::Action hovered)
{
    RECT client{};
    if (!GetClientRect(hwnd, &client) || client.right == 0 || client.bottom == 0) return;
    const auto buffer = buffer_.prepare(output, client.right, client.bottom);
    if (!buffer) return;
    const bool rebuildBackdrop = !backdrop_.matches(client.right, client.bottom);
    const auto backdrop = backdrop_.prepare(output, client.right, client.bottom);
    if (!backdrop) return;

    const auto area = viewport(hwnd);
    //reuse the background until the window changes size
    if (rebuildBackdrop) {
        Gdiplus::Graphics graphics(backdrop);
        graphics.Clear(Gdiplus::Color(0xFF000000u | view::background));
        configureGraphics(graphics, area);
        view::drawBackground(graphics, assets_);
    }

    BitBlt(buffer, 0, 0, client.right, client.bottom, backdrop, 0, 0, SRCCOPY);
    {
        Gdiplus::Graphics graphics(buffer);
        configureGraphics(graphics, area);
        view::draw(graphics, state, assets_, hovered);
    }
    //copy the finished frame to the window to avoid flicker
    BitBlt(output, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);
}
