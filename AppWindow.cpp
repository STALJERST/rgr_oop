#include "AppWindow.h"

#include <windowsx.h>
#include <cwchar>
#include <string>

namespace {
std::string wideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int size = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), result.data(), size, nullptr, nullptr);
    return result;
}

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int size = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), result.data(), size);
    return result;
}

std::wstring getControlText(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return L"";
    std::wstring buf(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(hwnd, buf.data(), len + 1);
    buf.resize(static_cast<size_t>(len));
    return buf;
}

bool parseDouble(HWND hwnd, double& outVal) {
    std::wstring text = getControlText(hwnd);
    for (wchar_t& ch : text) {
        if (ch == L',') ch = L'.';
    }
    if (text.empty()) return false;
    wchar_t* endPtr = nullptr;
    double val = std::wcstod(text.c_str(), &endPtr);
    if (endPtr == text.c_str()) return false;
    while (*endPtr == L' ' || *endPtr == L'\t') ++endPtr;
    if (*endPtr != L'\0') return false;
    outVal = val;
    return true;
}

bool parseInt(HWND hwnd, int& outVal) {
    std::wstring text = getControlText(hwnd);
    if (text.empty()) return false;
    wchar_t* endPtr = nullptr;
    long val = std::wcstol(text.c_str(), &endPtr, 10);
    if (endPtr == text.c_str()) return false;
    while (*endPtr == L' ' || *endPtr == L'\t') ++endPtr;
    if (*endPtr != L'\0') return false;
    outVal = static_cast<int>(val);
    return true;
}
} // namespace

AppWindow::~AppWindow() {
    if (uiFont_) DeleteObject(uiFont_);
    if (boldFont_) DeleteObject(boldFont_);
}

bool AppWindow::create(HINSTANCE hInstance, int nCmdShow) {
    hInstance_ = hInstance;

    WNDCLASSEXW mainWc{};
    mainWc.cbSize = sizeof(mainWc);
    mainWc.style = CS_HREDRAW | CS_VREDRAW;
    mainWc.lpfnWndProc = MainWndProc;
    mainWc.hInstance = hInstance_;
    mainWc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    mainWc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    mainWc.lpszClassName = L"RgrSurfaceMainWindow";
    if (!RegisterClassExW(&mainWc)) return false;

    WNDCLASSEXW vpWc{};
    vpWc.cbSize = sizeof(vpWc);
    vpWc.style = CS_HREDRAW | CS_VREDRAW;
    vpWc.lpfnWndProc = ViewportWndProc;
    vpWc.hInstance = hInstance_;
    vpWc.hCursor = LoadCursor(nullptr, IDC_SIZEALL);
    vpWc.hbrBackground = nullptr;
    vpWc.lpszClassName = L"RgrSurfaceViewport3D";
    if (!RegisterClassExW(&vpWc)) return false;

    uiFont_ = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    boldFont_ = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    hwndMain_ = CreateWindowExW(
        0, L"RgrSurfaceMainWindow",
        L"Побудова поверхонь функцій z = f(x, y)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1120, 680,
        nullptr, nullptr, hInstance_, this);

    if (!hwndMain_) return false;

    ShowWindow(hwndMain_, nCmdShow);
    UpdateWindow(hwndMain_);
    return true;
}

int AppWindow::runMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

void AppWindow::createControls() {
    auto makeCtrl = [&](const wchar_t* cls, const wchar_t* text, DWORD style, DWORD exStyle,
                        int x, int y, int w, int h, int id, bool bold = false) -> HWND {
        HWND hwnd = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
                                    x, y, w, h, hwndMain_,
                                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                    hInstance_, nullptr);
        SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(bold ? boldFont_ : uiFont_), TRUE);
        return hwnd;
    };

    // --- Section 1: Surface z = f(x, y) ---
    makeCtrl(L"BUTTON", L"Поверхня z = f(x, y)", BS_GROUPBOX, 0, 10, 8, 320, 222, 0, true);

    makeCtrl(L"STATIC", L"f(x, y) =", 0, 0, 20, 34, 60, 20, 0);
    editFormula_ = makeCtrl(L"EDIT", L"sin(sqrt(x^2 + y^2))",
                            ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE,
                            82, 31, 238, 24, ID_EDIT_FORMULA);

    makeCtrl(L"STATIC", L"Приклади:", 0, 0, 20, 64, 62, 20, 0);
    comboPresets_ = makeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                             82, 61, 238, 200, ID_COMBO_PRESETS);
    const wchar_t* presets[] = {
        L"sin(sqrt(x^2 + y^2))",
        L"sin(x) * cos(y)",
        L"0.15 * (x^2 - y^2)",
        L"0.1 * (x^2 + y^2)",
        L"cos(x) + sin(y)",
        L"3 * exp(-0.15 * (x^2 + y^2))"
    };
    for (const wchar_t* p : presets) {
        SendMessageW(comboPresets_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p));
    }
    SendMessageW(comboPresets_, CB_SETCURSEL, 0, 0);

    makeCtrl(L"STATIC", L"X від:", 0, 0, 20, 96, 36, 20, 0);
    editXMin_ = makeCtrl(L"EDIT", L"-5", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 58, 93, 50, 23, ID_EDIT_XMIN);
    makeCtrl(L"STATIC", L"до:", 0, 0, 113, 96, 22, 20, 0);
    editXMax_ = makeCtrl(L"EDIT", L"5", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 137, 93, 50, 23, ID_EDIT_XMAX);

    makeCtrl(L"STATIC", L"Y від:", 0, 0, 195, 96, 36, 20, 0);
    editYMin_ = makeCtrl(L"EDIT", L"-5", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 231, 93, 40, 23, ID_EDIT_YMIN);
    makeCtrl(L"STATIC", L"до:", 0, 0, 273, 96, 18, 20, 0);
    editYMax_ = makeCtrl(L"EDIT", L"5", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 291, 93, 29, 23, ID_EDIT_YMAX);

    makeCtrl(L"STATIC", L"Сітка (кроків):", 0, 0, 20, 128, 95, 20, 0);
    editSteps_ = makeCtrl(L"EDIT", L"28", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 118, 125, 52, 23, ID_EDIT_STEPS);
    makeCtrl(L"BUTTON", L"Побудувати", BS_PUSHBUTTON | WS_TABSTOP, 0, 182, 124, 138, 26, ID_BTN_PLOT, true);

    chkSurfaceVisible_ = makeCtrl(L"BUTTON", L"Показати поверхню", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                  20, 159, 155, 22, ID_CHK_SURFACE_VISIBLE);
    SendMessageW(chkSurfaceVisible_, BM_SETCHECK, BST_CHECKED, 0);

    chkSurfaceFill_ = makeCtrl(L"BUTTON", L"Заливка поверхні", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                               182, 159, 138, 22, ID_CHK_SURFACE_FILL);
    SendMessageW(chkSurfaceFill_, BM_SETCHECK, BST_CHECKED, 0);

    lblStatus_ = makeCtrl(L"STATIC", L"Готово", 0, 0, 20, 189, 300, 32, ID_LBL_STATUS);

    // --- Section 2: Supported formula syntax ---
    makeCtrl(L"BUTTON", L"Підтримувані вирази", BS_GROUPBOX, 0, 10, 238, 320, 148, 0, true);
    makeCtrl(L"STATIC",
             L"Змінні: x, y\n"
             L"Константи: pi, e\n"
             L"Оператори: +  -  *  /  ^\n"
             L"Функції: sin, cos, tan (tg), asin, acos, atan,\n"
             L"sqrt, abs, exp, ln, log (lg), sinh, cosh,\n"
             L"tanh, floor, ceil",
             0, 0, 22, 262, 296, 112, 0);

    // --- Section 3: Camera ---
    makeCtrl(L"BUTTON", L"Керування камерою", BS_GROUPBOX, 0, 10, 394, 320, 92, 0, true);
    makeCtrl(L"STATIC", L"ЛКМ: обертання | ПКМ: зсув | Колесо: зум", 0, 0, 22, 418, 296, 20, 0);
    makeCtrl(L"BUTTON", L"Скинути камеру", BS_PUSHBUTTON | WS_TABSTOP, 0, 22, 444, 140, 28, ID_BTN_RESET_CAM);

    // --- 3D Viewport ---
    hwndViewport_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"RgrSurfaceViewport3D", L"",
        WS_CHILD | WS_VISIBLE,
        PANEL_WIDTH, 0, 600, 600,
        hwndMain_, nullptr, hInstance_, this);

    onPlotSurface();
}

void AppWindow::layoutChildren() {
    if (!hwndMain_ || !hwndViewport_) return;
    RECT rc{};
    GetClientRect(hwndMain_, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int vpW = (w > PANEL_WIDTH) ? (w - PANEL_WIDTH) : 1;
    int vpH = (h > 0) ? h : 1;
    MoveWindow(hwndViewport_, PANEL_WIDTH, 0, vpW, vpH, TRUE);
}

void AppWindow::invalidateViewport() {
    if (hwndViewport_) {
        InvalidateRect(hwndViewport_, nullptr, FALSE);
    }
}

void AppWindow::onPlotSurface() {
    std::string formula = wideToUtf8(getControlText(editFormula_));
    double xMin = -5.0, xMax = 5.0, yMin = -5.0, yMax = 5.0;
    int steps = 28;

    if (!parseDouble(editXMin_, xMin) || !parseDouble(editXMax_, xMax) ||
        !parseDouble(editYMin_, yMin) || !parseDouble(editYMax_, yMax) ||
        !parseInt(editSteps_, steps)) {
        SetWindowTextW(lblStatus_, L"Помилка: перевірте числові межі X, Y та кроки");
        return;
    }

    std::string err;
    if (!scene_.getSurface().rebuild(formula, xMin, xMax, yMin, yMax, steps, err)) {
        SetWindowTextW(lblStatus_, (L"Помилка: " + utf8ToWide(err)).c_str());
        return;
    }

    SetWindowTextW(lblStatus_, L"Поверхню побудовано успішно");
    invalidateViewport();
}

void AppWindow::onPresetSelected() {
    LRESULT idx = SendMessageW(comboPresets_, CB_GETCURSEL, 0, 0);
    if (idx == CB_ERR) return;
    LRESULT len = SendMessageW(comboPresets_, CB_GETLBTEXTLEN, static_cast<WPARAM>(idx), 0);
    if (len <= 0) return;

    std::wstring text(static_cast<size_t>(len) + 1, L'\0');
    SendMessageW(comboPresets_, CB_GETLBTEXT, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(text.data()));
    text.resize(static_cast<size_t>(len));

    SetWindowTextW(editFormula_, text.c_str());
    onPlotSurface();
}

LRESULT CALLBACK AppWindow::MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<AppWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwndMain_ = hwnd;
    } else {
        self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->handleMainMessage(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK AppWindow::ViewportWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<AppWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwndViewport_ = hwnd;
    } else {
        self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->handleViewportMessage(hwnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT AppWindow::handleMainMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        createControls();
        layoutChildren();
        return 0;

    case WM_SIZE:
        layoutChildren();
        return 0;

    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = 760;
        mmi->ptMinTrackSize.y = 530;
        return 0;
    }

    case WM_MOUSEWHEEL: {
        POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        RECT vpRect{};
        GetWindowRect(hwndViewport_, &vpRect);
        if (PtInRect(&vpRect, pt)) {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            camera_.zoom(static_cast<double>(delta) / WHEEL_DELTA);
            invalidateViewport();
            return 0;
        }
        break;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        switch (id) {
        case ID_BTN_PLOT:
            onPlotSurface();
            return 0;
        case ID_COMBO_PRESETS:
            if (code == CBN_SELCHANGE) onPresetSelected();
            return 0;
        case ID_CHK_SURFACE_VISIBLE:
            scene_.getSurface().setVisible(SendMessageW(chkSurfaceVisible_, BM_GETCHECK, 0, 0) == BST_CHECKED);
            invalidateViewport();
            return 0;
        case ID_CHK_SURFACE_FILL:
            scene_.getSurface().setFillEnabled(SendMessageW(chkSurfaceFill_, BM_GETCHECK, 0, 0) == BST_CHECKED);
            invalidateViewport();
            return 0;
        case ID_BTN_RESET_CAM:
            camera_.reset();
            invalidateViewport();
            return 0;
        default:
            break;
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT AppWindow::handleViewportMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        scene_.render(canvas_, rc.right - rc.left, rc.bottom - rc.top, camera_, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        SetCapture(hwnd);
        rotating_ = true;
        lastMouse_.x = GET_X_LPARAM(lParam);
        lastMouse_.y = GET_Y_LPARAM(lParam);
        return 0;

    case WM_LBUTTONUP:
        if (rotating_) {
            rotating_ = false;
            ReleaseCapture();
        }
        return 0;

    case WM_RBUTTONDOWN:
        SetFocus(hwnd);
        SetCapture(hwnd);
        panning_ = true;
        lastMouse_.x = GET_X_LPARAM(lParam);
        lastMouse_.y = GET_Y_LPARAM(lParam);
        return 0;

    case WM_RBUTTONUP:
        if (panning_) {
            panning_ = false;
            ReleaseCapture();
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);
        int dx = x - lastMouse_.x;
        int dy = y - lastMouse_.y;
        lastMouse_.x = x;
        lastMouse_.y = y;

        if (rotating_) {
            camera_.orbit(-dx * 0.008, dy * 0.008);
            invalidateViewport();
        } else if (panning_) {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            camera_.pan(static_cast<double>(dx), static_cast<double>(dy),
                        rc.right - rc.left, rc.bottom - rc.top);
            invalidateViewport();
        }
        return 0;
    }

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        camera_.zoom(static_cast<double>(delta) / WHEEL_DELTA);
        invalidateViewport();
        return 0;
    }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
