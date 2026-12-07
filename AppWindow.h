#pragma once

#include "Camera3D.h"
#include "Canvas3D.h"
#include "Scene.h"
#include <windows.h>

class AppWindow {
public:
    AppWindow() = default;
    ~AppWindow();

    bool create(HINSTANCE hInstance, int nCmdShow);
    int runMessageLoop();

private:
    static constexpr int PANEL_WIDTH = 340;

    enum ControlId {
        ID_EDIT_FORMULA = 101,
        ID_COMBO_PRESETS,
        ID_EDIT_XMIN,
        ID_EDIT_XMAX,
        ID_EDIT_YMIN,
        ID_EDIT_YMAX,
        ID_EDIT_STEPS,
        ID_BTN_PLOT,
        ID_CHK_SURFACE_VISIBLE,
        ID_CHK_SURFACE_FILL,
        ID_LBL_STATUS,
        ID_BTN_RESET_CAM
    };

    HINSTANCE hInstance_ = nullptr;
    HWND hwndMain_ = nullptr;
    HWND hwndViewport_ = nullptr;
    HFONT uiFont_ = nullptr;
    HFONT boldFont_ = nullptr;

    // Controls
    HWND editFormula_ = nullptr;
    HWND comboPresets_ = nullptr;
    HWND editXMin_ = nullptr;
    HWND editXMax_ = nullptr;
    HWND editYMin_ = nullptr;
    HWND editYMax_ = nullptr;
    HWND editSteps_ = nullptr;
    HWND chkSurfaceVisible_ = nullptr;
    HWND chkSurfaceFill_ = nullptr;
    HWND lblStatus_ = nullptr;

    // Scene & 3D rendering
    Scene scene_;
    Camera3D camera_;
    Canvas3D canvas_;

    // Viewport mouse state
    bool rotating_ = false;
    bool panning_ = false;
    POINT lastMouse_{};

    void createControls();
    void layoutChildren();
    void invalidateViewport();

    void onPlotSurface();
    void onPresetSelected();

    static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK ViewportWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMainMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleViewportMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
};
