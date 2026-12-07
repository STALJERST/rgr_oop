#include "AppWindow.h"
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    AppWindow app;
    if (!app.create(hInstance, nCmdShow)) {
        MessageBoxW(nullptr, L"Не вдалося створити головне вікно програми.", L"Помилка", MB_ICONERROR | MB_OK);
        return 1;
    }
    return app.runMessageLoop();
}
