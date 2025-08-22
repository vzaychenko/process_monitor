#include <windows.h>

#include "AppWindow.hpp"
#include "Logger.hpp"

int APIENTRY
WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // Initialize GDI+
    Gdiplus::GdiplusStartupInput gdiplusStartupInput{};
    ULONG_PTR                    gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok)
    {
        MessageBoxW(nullptr, L"Failed to initialize GDI+.", L"Process Monitor", MB_ICONERROR | MB_OK);
        return -1;
    }

    AppWindow app;
    if (!app.Create(hInstance, nCmdShow))
    {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return -1;
    }

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    Logger::Instance().Info(L"Application exiting.");
    Gdiplus::GdiplusShutdown(gdiplusToken);

    return static_cast<int>(msg.wParam);
}