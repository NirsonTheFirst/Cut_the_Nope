#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")

#include "window.h"

#include "renderer.h"
#include "state.h"
#include "scene.h"

#include <algorithm>
#include <chrono>

namespace {

using Clock = std::chrono::steady_clock;

constexpr UINT_PTR simulationTimer = 1;
constexpr UINT timerIntervalMs = 8;
constexpr double maximumFrameTime = 0.05;
constexpr LPARAM wasKeyDown = 1L << 30;

struct Window {
    game::State app;
    FrameRenderer renderer;
    game::Action hovered = game::Action::none;
    Clock::time_point tick = Clock::now();
    double accumulator = 0;
    bool swiping = false;
    bool draggingLength = false;
    rope::Vec previousPointer;
};
void trigger(HWND hwnd, Window& window, game::Action action)
{
    if (action == game::Action::none) return;
    if (GetCapture() == hwnd) ReleaseCapture();
    window.app.trigger(action);
    //start counting time again after a command such as pause or reset
    window.tick = Clock::now();
    window.accumulator = 0;
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM key, LPARAM data)
{
    if (message == WM_NCCREATE) {
        //save the game window data so later messages can use it
        const auto info = reinterpret_cast<CREATESTRUCTW*>(data);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(info->lpCreateParams));
    }
    auto* window = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!window) return DefWindowProcW(hwnd, message, key, data);

    switch (message) {
    case WM_CREATE:
        window->tick = Clock::now();
        return SetTimer(hwnd, simulationTimer, timerIntervalMs, nullptr) ? 0 : -1;
    case WM_TIMER: {
        const auto now = Clock::now();
        const double elapsed = std::chrono::duration<double>(now - window->tick).count();
        window->tick = now;
        if (window->app.running) {
            //use fixed steps even when timer messages arrive at different times
            window->accumulator += std::min(elapsed, maximumFrameTime);
            while (window->app.running && window->accumulator >= rope::timeStep) {
                window->app.advance();
                window->accumulator -= rope::timeStep;
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const auto position = pointerPosition(hwnd, data);
        const auto action = view::buttonAt(position);
        if (action != game::Action::none) {
            trigger(hwnd, *window, action);
        } else if (view::isOnLengthSlider(position)) {
            window->app.setLength(view::ropeLengthAt(position.x));
            window->draggingLength = true;
            //keep getting mouse input if the pointer leaves the window
            SetCapture(hwnd);
        } else if (view::isInScene(position) && window->app.canCut()) {
            window->swiping = true;
            window->previousPointer = view::toWorld(position);
            SetCapture(hwnd);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP: {
        const auto position = pointerPosition(hwnd, data);
        if (window->draggingLength) {
            window->app.setLength(view::ropeLengthAt(position.x));
            if (message == WM_LBUTTONUP) ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        const auto action = view::buttonAt(position);
        const bool hoverChanged = window->hovered != action;
        window->hovered = action;
        bool cut = false;
        if (window->swiping) {
            //check the full path between the last two mouse positions
            const auto next = view::toWorld(position);
            cut = window->app.scene.swipe(window->previousPointer, next);
            window->previousPointer = next;
            if (cut || message == WM_LBUTTONUP) {
                window->swiping = false;
                ReleaseCapture();
            }
        }
        if (hoverChanged || cut) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_CAPTURECHANGED:
        window->swiping = false;
        window->draggingLength = false;
        return 0;
    case WM_KEYDOWN: {
        //ignore repeated messages when a key is held down
        if ((data & wasKeyDown) != 0) return 0;
        auto action = game::Action::none;
        switch (key) {
        case VK_SPACE: action = game::Action::toggle; break;
        case 'R': action = game::Action::reset; break;
        case 'X': action = game::Action::cut; break;
        case '1': action = game::Action::early; break;
        case '2': action = game::Action::accurate; break;
        case VK_OEM_MINUS:
        case VK_SUBTRACT: action = game::Action::shorter; break;
        case VK_OEM_PLUS:
        case VK_ADD: action = game::Action::longer; break;
        }
        trigger(hwnd, *window, action);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        const auto output = BeginPaint(hwnd, &ps);
        window->renderer.paint(hwnd, output, window->app, window->hovered);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        window->renderer.paint(hwnd, reinterpret_cast<HDC>(key), window->app, window->hovered);
        return 0;
    case WM_ERASEBKGND:
        //the frame already covers the background, so Windows can skip clearing it
        return 1;
    case WM_DESTROY:
        KillTimer(hwnd, simulationTimer);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, key, data);
}

int runWindow(HINSTANCE instance, int show)
{
    SetProcessDPIAware();
    WNDCLASSW windowClass{};
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = L"CutTheNope";
    if (!RegisterClassW(&windowClass)) return 1;

    Window state;
    if (!state.renderer.ready()) {
        MessageBoxW(nullptr, L"Could not load the game images.", L"Cut the Nope", MB_OK | MB_ICONERROR);
        return 1;
    }
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    //fit the window into the space available on the screen
    const DWORD style = WS_OVERLAPPEDWINDOW;
    RECT frame{ 0, 0, view::width, view::height };
    AdjustWindowRect(&frame, style, FALSE);
    const int width = std::min(static_cast<int>(frame.right - frame.left), static_cast<int>(work.right - work.left));
    const int height = std::min(static_cast<int>(frame.bottom - frame.top), static_cast<int>(work.bottom - work.top));
    const auto hwnd = CreateWindowExW(0, windowClass.lpszClassName, L"Cut the Nope", style,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height, nullptr, nullptr, instance, &state);
    if (!hwnd) return 1;

    ShowWindow(hwnd, show);
    MSG message{};
    int result;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return result < 0 ? 1 : static_cast<int>(message.wParam);
}

}

int runGame(HINSTANCE instance, int show)
{
    // keep GraphicsDeviceInterface+(.png\.jpeg formats)
    // running until the game window and its images are gone
    ULONG_PTR token = 0;
    const Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) return 1;
    const int result = runWindow(instance, show);
    Gdiplus::GdiplusShutdown(token);
    return result;
}
