#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "window.h"

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int show)
{
    return runGame(instance, show);
}
