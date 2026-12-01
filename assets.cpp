#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

#include "assets.h"

#include <array>

namespace view {

constexpr int firstSpriteResource = 101;

struct ReleaseStream {
    void operator()(IStream* stream) const { stream->Release(); }
};

struct Assets::Data {
    std::array<std::unique_ptr<Gdiplus::Bitmap>, Assets::count> sprites;
};

Assets::Assets() : data_(std::make_unique<Data>())
{
    const auto module = GetModuleHandleW(nullptr);
    //the image numbers in sprites.rc follow the order in Assets::Sprite
    for (std::size_t i = 0; i < data_->sprites.size(); ++i) {
        const auto resource = FindResource(module, MAKEINTRESOURCE(firstSpriteResource + i), RT_RCDATA);
        if (!resource) continue;
        const auto memory = LoadResource(module, resource);
        if (!memory) continue;
        const auto bytes = static_cast<const BYTE*>(LockResource(memory));
        if (!bytes) continue;

        std::unique_ptr<IStream, ReleaseStream> stream(SHCreateMemStream(bytes, SizeofResource(module, resource)));
        if (!stream) continue;
        const std::unique_ptr<Gdiplus::Bitmap> decoded(Gdiplus::Bitmap::FromStream(stream.get()));
        if (!decoded || decoded->GetLastStatus() != Gdiplus::Ok) continue;

        //copy the image so it can still be used after the stream closes
        const int imageWidth = decoded->GetWidth();
        const int imageHeight = decoded->GetHeight();
        auto bitmap = std::make_unique<Gdiplus::Bitmap>(imageWidth, imageHeight, PixelFormat32bppPARGB);
        Gdiplus::Graphics graphics(bitmap.get());
        graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
        if (graphics.DrawImage(decoded.get(), 0, 0, imageWidth, imageHeight) == Gdiplus::Ok) {
            data_->sprites[i] = std::move(bitmap);
        }
    }
}

Assets::~Assets() = default;

bool Assets::ready() const
{
    for (const auto& image : data_->sprites) {
        if (!image) return false;
    }
    return true;
}

Gdiplus::Bitmap* Assets::get(Sprite sprite) const
{
    return data_->sprites[sprite].get();
}

}
