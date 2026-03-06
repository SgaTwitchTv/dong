#include <windows.h>
#include <cstdlib>
#include "pong_app.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show_command)
{
    try
    {
        pong_app app(instance);
        return app.run(show_command);
    }
    catch (...)
    {
        MessageBoxW(nullptr, L"Application failed to start.", L"Error", MB_ICONERROR);
        return EXIT_FAILURE;
    }
}