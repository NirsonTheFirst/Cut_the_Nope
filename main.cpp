#include "window.h"

int wmain(int argc, wchar_t* argv[])
{
    return argc > 0 ? runGame(argv[0]) : 1;
}
