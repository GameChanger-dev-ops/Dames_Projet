#include "PleinEcran.hpp"

#if defined(_WIN32)
#include <windows.h>

namespace dames::fenetre {
namespace {
HWND g_fenetre = nullptr;
LONG_PTR g_style = 0;
WINDOWPLACEMENT g_place{};
bool g_plein = false;
}

void preparer() {
    g_fenetre = GetActiveWindow();
    if (g_fenetre == nullptr) return;
    const LONG_PTR style = GetWindowLongPtrW(g_fenetre, GWL_STYLE);
    SetWindowLongPtrW(g_fenetre, GWL_STYLE, style | WS_MAXIMIZEBOX | WS_THICKFRAME);
    SetWindowPos(g_fenetre, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void pleinEcran(bool actif) {
    if (g_fenetre == nullptr) preparer();
    if (g_fenetre == nullptr || actif == g_plein) return;
    if (actif) {
        g_style = GetWindowLongPtrW(g_fenetre, GWL_STYLE);
        g_place.length = sizeof(g_place);
        GetWindowPlacement(g_fenetre, &g_place);
        MONITORINFO ecran{};
        ecran.cbSize = sizeof(ecran);
        GetMonitorInfoW(MonitorFromWindow(g_fenetre, MONITOR_DEFAULTTONEAREST), &ecran);
        SetWindowLongPtrW(g_fenetre, GWL_STYLE, g_style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW));
        const RECT &r = ecran.rcMonitor;
        SetWindowPos(g_fenetre, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED);
    } else {
        // On remet le style et la place d'avant.
        SetWindowLongPtrW(g_fenetre, GWL_STYLE, g_style);
        SetWindowPlacement(g_fenetre, &g_place);
        SetWindowPos(g_fenetre, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    g_plein = actif;
}
} // namespace dames::fenetre
#else
namespace dames::fenetre {
void preparer() {}
void pleinEcran(bool) {}
} // namespace dames::fenetre
#endif
