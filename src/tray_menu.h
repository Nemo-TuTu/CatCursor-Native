#pragma once

#include "canvas2d.h"
#include <windows.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace cat {

// Native Windows 11 Fluent cascading MenuFlyout (TranslucentTB-style) for the system tray.
// - Single-column minimalist layout with crisp 1.25px monochrome Fluent line icons,
//   clean checkmarks (✓), radio dots (•), subtle right chevrons (›), and cascading
//   real-time Acrylic submenus.
// - Windows 11 22H2+: uses native DWMWA_SYSTEMBACKDROP_TYPE (DWMSBT_TRANSIENTWINDOW) +
//   DWMWCP_ROUND + DwmExtendFrameIntoClientArea for genuine 120Hz live Acrylic blur,
//   native 8px rounded corners, native 1px border & shadow, while keeping CatCursor.exe
//   at 0 MiB VRAM (no D3D/DXGI/DirectComposition context in our process).
// - Windows 10/8/7: graceful fallback to a matching clean frosted layered MenuFlyout.
// - Zero resident memory overhead: all DIBs, fonts, theme handles, and windows are freed on close.
class LiquidGlassMenu {
public:
    struct State {
        int coat = 2;              // 0=Black, 1=Orange, 2=Calico, 3=Jianzhou
        int sizeVal = 78;          // 55, 78, 116
        int cursorStyle = 0;       // 0=CatnipWand, 1=Native, 2=CatnipStatic, 3=LaserDot
        int yarnMode = 1;          // 0=Always, 1=HideOnFileDrag, 2=Disabled
        int followSpeed = 0;       // 0=Standard, 1=Fast, 2=Classic
        int fpsCap = 0;            // 0=Auto, 60, 30
        int langMode = 0;          // 0=Auto, 1=Zh, 2=En
        bool isEnglish = false;    // resolved display language
        bool autoPauseFs = true;
        bool funAnims = true;
        bool textFade = true;
        bool hideCapture = false;
        bool autoStart = false;
        bool userPaused = false;
        bool autoPaused = false;
        double liveFps = 0.0;
    };

    using ActionCallback = std::function<void(UINT cmdId, bool closeAfter)>;
    using StateGetter    = std::function<State()>;

    struct CmdIds {
        UINT coatBlack, coatOrange, coatCalico, coatJianzhou;
        UINT sizeSmall, sizeMedium, sizeLarge;
        UINT curCatnip, curCatnipStatic, curLaserDot, curNative;
        UINT yarnHideFile, yarnAlways, yarnOff;
        UINT followStandard, followFast, followClassic;
        UINT fpsAuto, fps60, fps30;
        UINT langAuto, langZh, langEn;
        UINT autoFs, funAnims, textFade, hideCapture, autoStart;
        UINT togglePause, exitApp;
    };

    ~LiquidGlassMenu() { close(); }

    HWND hwnd() const { return mainSurf_.hwnd; }
    HWND subHwnd() const { return subSurf_.hwnd; }
    bool isOpen() const { return mainSurf_.hwnd != nullptr && IsWindow(mainSurf_.hwnd); }
    bool isSubOpen() const { return subSurf_.hwnd != nullptr && IsWindow(subSurf_.hwnd); }

    bool containsScreenPoint(POINT pt) const {
        auto inHwnd = [&](HWND h) {
            if (!h || !IsWindow(h)) return false;
            RECT r{};
            return GetWindowRect(h, &r) && pt.x >= r.left && pt.x < r.right && pt.y >= r.top && pt.y < r.bottom;
        };
        return inHwnd(mainSurf_.hwnd) || inHwnd(subSurf_.hwnd);
    }

    // Helper for automated self-test: locate center of a main-menu item by cmdId or submenu index.
    bool getMainItemCenterByCmd(UINT cmdId, int& outX, int& outY) const {
        for (const auto& it : mainItems_) {
            if (it.cmdId == cmdId) {
                outX = static_cast<int>(std::lround((it.x + it.w * 0.5) * dpi_));
                outY = static_cast<int>(std::lround((it.y + it.h * 0.5) * dpi_));
                return true;
            }
        }
        return false;
    }

    bool getMainSubmenuCenter(int subIdx, int& outX, int& outY) const {
        for (const auto& it : mainItems_) {
            if (it.kind == RowKind::Submenu && it.subIdx == subIdx) {
                outX = static_cast<int>(std::lround((it.x + it.w * 0.5) * dpi_));
                outY = static_cast<int>(std::lround((it.y + it.h * 0.5) * dpi_));
                return true;
            }
        }
        return false;
    }

    bool getSubItemCenterByCmd(UINT cmdId, int& outX, int& outY) const {
        for (const auto& it : subItems_) {
            if (it.cmdId == cmdId) {
                outX = static_cast<int>(std::lround((it.x + it.w * 0.5) * dpi_));
                outY = static_cast<int>(std::lround((it.y + it.h * 0.5) * dpi_));
                return true;
            }
        }
        return false;
    }

    void close() {
        bool wasOpen = (mainSurf_.hwnd != nullptr || subSurf_.hwnd != nullptr);
        closeSubmenu();
        destroySurface(mainSurf_);
        releaseSharedResources();
        mainHover_ = -1;
        mainPressed_ = -1;
        openSubIdx_ = -1;
        mainTrackingLeave_ = false;
        useNativeAcrylic_ = false;
        if (wasOpen) {
            SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
        }
    }

    bool wasJustDismissedByTray() const {
        return dismissedByTrayMs_ != 0 && (GetTickCount64() - dismissedByTrayMs_) < 260;
    }

    void setExcludeFromCapture(bool exclude) {
        excludeCapture_ = exclude;
        DWORD aff = exclude ? 0x00000011u : 0x00000000u;
        if (mainSurf_.hwnd) SetWindowDisplayAffinity(mainSurf_.hwnd, aff);
        if (subSurf_.hwnd)  SetWindowDisplayAffinity(subSurf_.hwnd, aff);
    }

    bool open(HINSTANCE hInst, POINT anchorPt, const RECT& workRect, double dpiScale,
              const CmdIds& ids, StateGetter getter, ActionCallback onAction, bool excludeCapture,
              bool showVisible = true) {
        close();
        dismissedByTrayMs_ = 0;
        hInst_ = hInst;
        ids_ = ids;
        getState_ = std::move(getter);
        onAction_ = std::move(onAction);
        excludeCapture_ = excludeCapture;
        showVisible_ = showVisible;
        workRect_ = workRect;
        dpi_ = std::clamp(dpiScale, 1.0, 3.0);
        darkTheme_ = isSystemDarkMode();

        ensureWindowClass(hInst);

        State st = getState_ ? getState_() : State{};
        bool tryNative = hasWin11DwmAcrylic();
        padDip_ = tryNative ? 0.0 : FALLBACK_SHADOW_PAD;
        buildMainLayout(st.isEnglish);

        int physW = std::max(64, static_cast<int>(std::lround((mainCardW_ + padDip_ * 2.0) * dpi_)));
        int physH = std::max(64, static_cast<int>(std::lround((mainCardH_ + padDip_ * 2.0) * dpi_)));
        int cardPhysW = static_cast<int>(std::lround(mainCardW_ * dpi_));
        int cardPhysH = static_cast<int>(std::lround(mainCardH_ * dpi_));
        int padPhys   = static_cast<int>(std::lround(padDip_ * dpi_));

        int margin = static_cast<int>(std::lround(8.0 * dpi_));
        int cardLeft = anchorPt.x - cardPhysW / 2;
        cardLeft = std::clamp(cardLeft, static_cast<int>(workRect_.left) + margin,
                              std::max(static_cast<int>(workRect_.left) + margin,
                                       static_cast<int>(workRect_.right) - cardPhysW - margin));

        int cardTop = anchorPt.y - cardPhysH - static_cast<int>(std::lround(8.0 * dpi_));
        if (cardTop < workRect_.top + margin) {
            cardTop = static_cast<int>(workRect_.bottom) - cardPhysH - margin;
        }
        if (cardTop < workRect_.top + margin) {
            cardTop = static_cast<int>(workRect_.top) + margin;
        }
        if (cardTop + cardPhysH > workRect_.bottom - margin) {
            cardTop = std::max(static_cast<int>(workRect_.top) + margin,
                               static_cast<int>(workRect_.bottom) - cardPhysH - margin);
        }

        mainSurf_.winX = cardLeft - padPhys;
        mainSurf_.winY = cardTop - padPhys;
        mainSurf_.physW = physW;
        mainSurf_.physH = physH;
        mainSurf_.isSub = false;

        if (tryNative) {
            mainSurf_.hwnd = CreateWindowExW(
                WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                kClassName, L"CatCursorMenu",
                WS_POPUP,
                mainSurf_.winX, mainSurf_.winY, physW, physH,
                nullptr, nullptr, hInst, this);
            if (mainSurf_.hwnd && applyWin11Acrylic(mainSurf_.hwnd, darkTheme_)) {
                useNativeAcrylic_ = true;
            } else {
                if (mainSurf_.hwnd) { HWND h = mainSurf_.hwnd; mainSurf_.hwnd = nullptr; DestroyWindow(h); }
                tryNative = false;
            }
        }

        if (!tryNative) {
            useNativeAcrylic_ = false;
            padDip_ = FALLBACK_SHADOW_PAD;
            buildMainLayout(st.isEnglish);
            physW = std::max(64, static_cast<int>(std::lround((mainCardW_ + padDip_ * 2.0) * dpi_)));
            physH = std::max(64, static_cast<int>(std::lround((mainCardH_ + padDip_ * 2.0) * dpi_)));
            padPhys = static_cast<int>(std::lround(padDip_ * dpi_));
            mainSurf_.winX = cardLeft - padPhys;
            mainSurf_.winY = cardTop - padPhys;
            mainSurf_.physW = physW;
            mainSurf_.physH = physH;
            mainSurf_.hwnd = CreateWindowExW(
                WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                kClassName, L"CatCursorMenu",
                WS_POPUP,
                mainSurf_.winX, mainSurf_.winY, physW, physH,
                nullptr, nullptr, hInst, this);
            if (!mainSurf_.hwnd) {
                close();
                return false;
            }
        }

        if (!createSharedResources(mainSurf_.hwnd) || !createSurfaceBuffers(mainSurf_, physW, physH)) {
            close();
            return false;
        }
        if (excludeCapture_) {
            SetWindowDisplayAffinity(mainSurf_.hwnd, 0x00000011u);
        }

        renderMainAndPresent();
        if (showVisible_) {
            ShowWindow(mainSurf_.hwnd, SW_SHOW);
            SetForegroundWindow(mainSurf_.hwnd);
            SetFocus(mainSurf_.hwnd);
            if (useNativeAcrylic_) {
                InvalidateRect(mainSurf_.hwnd, nullptr, FALSE);
                UpdateWindow(mainSurf_.hwnd);
            }
        }
        return true;
    }

    // Offline preview renderer: composites BOTH the main MenuFlyout AND an open left-cascading submenu
    // (matching TranslucentTB's exact layout!) onto a clean dark or light backdrop for visual verification.
    bool renderPreview(const State& st, const CmdIds& ids, double dpiScale, bool darkBg,
                       std::vector<uint32_t>& outBgra, int& outW, int& outH) {
        ids_ = ids;
        dpi_ = std::clamp(dpiScale, 1.0, 3.0);
        darkTheme_ = darkBg;
        useNativeAcrylic_ = false;
        padDip_ = FALLBACK_SHADOW_PAD;

        buildMainLayout(st.isEnglish);
        openSubIdx_ = 0; // Preview "猫咪花色 / Cat Coat" cascading submenu open on the left!
        mainHover_ = 0;
        subHover_ = -1;
        buildSubLayout(openSubIdx_, st.isEnglish);

        int mainW = std::max(64, static_cast<int>(std::lround((mainCardW_ + padDip_ * 2.0) * dpi_)));
        int mainH = std::max(64, static_cast<int>(std::lround((mainCardH_ + padDip_ * 2.0) * dpi_)));
        int subW  = std::max(64, static_cast<int>(std::lround((subCardW_  + padDip_ * 2.0) * dpi_)));
        int subH  = std::max(64, static_cast<int>(std::lround((subCardH_  + padDip_ * 2.0) * dpi_)));

        if (!createSharedResources(nullptr) ||
            !createSurfaceBuffers(mainSurf_, mainW, mainH) ||
            !createSurfaceBuffers(subSurf_, subW, subH)) {
            destroySurface(subSurf_);
            destroySurface(mainSurf_);
            releaseSharedResources();
            return false;
        }

        renderSurface(mainSurf_, mainItems_, mainDividers_, mainCardW_, mainCardH_, mainHover_, -1, st, false);
        renderSurface(subSurf_, subItems_, subDividers_, subCardW_, subCardH_, subHover_, -1, st, true);

        // Compose side-by-side: [Submenu on left] [gap 2 DIP] [Main menu on right]
        int overlap = static_cast<int>(std::lround((padDip_ * 2.0 - 2.0) * dpi_));
        outW = subW + mainW - overlap;
        outH = std::max(mainH, subH);
        outBgra.assign(static_cast<size_t>(outW) * outH, 0);

        // Clean dark or light desktop wallpaper backdrop
        for (int y = 0; y < outH; ++y) {
            double v = static_cast<double>(y) / std::max(1, outH - 1);
            for (int x = 0; x < outW; ++x) {
                double u = static_cast<double>(x) / std::max(1, outW - 1);
                uint32_t r = darkBg ? static_cast<uint32_t>(18 + 14 * u) : static_cast<uint32_t>(224 + 12 * (1.0 - u));
                uint32_t g = darkBg ? static_cast<uint32_t>(20 + 12 * v) : static_cast<uint32_t>(232 + 10 * v);
                uint32_t b = darkBg ? static_cast<uint32_t>(26 + 18 * (1.0 - u)) : static_cast<uint32_t>(244 + 6 * u);
                outBgra[static_cast<size_t>(y) * outW + x] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
            }
        }

        auto blitOver = [&](const uint32_t* src, int sw, int sh, int ox, int oy) {
            for (int y = 0; y < sh; ++y) {
                int dy = oy + y;
                if (dy < 0 || dy >= outH) continue;
                for (int x = 0; x < sw; ++x) {
                    int dx = ox + x;
                    if (dx < 0 || dx >= outW) continue;
                    uint32_t fg = src[static_cast<size_t>(y) * sw + x];
                    uint32_t fa = (fg >> 24) & 0xFFu;
                    if (fa == 0) continue;
                    uint32_t bg = outBgra[static_cast<size_t>(dy) * outW + dx];
                    uint32_t inv = 255u - fa;
                    uint32_t r = std::min(255u, ((fg >> 16) & 0xFFu) + (((bg >> 16) & 0xFFu) * inv + 127u) / 255u);
                    uint32_t g = std::min(255u, ((fg >> 8) & 0xFFu)  + (((bg >> 8) & 0xFFu)  * inv + 127u) / 255u);
                    uint32_t b = std::min(255u, (fg & 0xFFu)         + ((bg & 0xFFu)         * inv + 127u) / 255u);
                    outBgra[static_cast<size_t>(dy) * outW + dx] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
                }
            }
        };

        // Main menu on right, submenu on left aligned with row 0
        blitOver(mainSurf_.bits, mainW, mainH, subW - overlap, 0);
        blitOver(subSurf_.bits, subW, subH, 0, 0);

        destroySurface(subSurf_);
        destroySurface(mainSurf_);
        releaseSharedResources();
        openSubIdx_ = -1;
        mainHover_ = -1;
        return true;
    }

private:
    static constexpr wchar_t kClassName[] = L"CatCursorLiquidGlassMenu";
    static constexpr double FALLBACK_SHADOW_PAD = 12.0;
    static constexpr double CARD_R = 8.0; // Windows 11 MenuFlyout native corner radius
    static constexpr double ROW_H  = 31.0;
    static constexpr double PAD_V  = 5.0;
    static constexpr double PAD_H  = 4.0;

    enum class RowKind {
        Submenu,
        Toggle,
        Radio,
        Action
    };

    enum class IconId {
        None = 0,
        Cat,
        Size,
        Cursor,
        Yarn,
        Follow,
        Fps,
        Globe,
        Pause,
        Exit
    };

    struct MenuRow {
        double x, y, w, h;
        RowKind kind;
        IconId icon;
        UINT cmdId;
        int val;
        int subIdx; // >= 0 for Submenu rows
        bool closeAfter;
        const wchar_t* labelZh;
        const wchar_t* labelEn;
    };

    struct Surface {
        HWND hwnd = nullptr;
        HDC dc = nullptr;
        HBITMAP dib = nullptr;
        HGDIOBJ oldBmp = nullptr;
        uint32_t* bits = nullptr;
        int winX = 0, winY = 0;
        int physW = 0, physH = 0;
        bool isSub = false;
        Canvas2D canvas;
    };

    struct DwmApi {
        using DwmSetAttrFn   = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        using DwmExtendFn    = HRESULT(WINAPI*)(HWND, const MARGINS*);
        using OpenThemeFn    = HTHEME(WINAPI*)(HWND, LPCWSTR);
        using CloseThemeFn   = HRESULT(WINAPI*)(HTHEME);
        using DrawThemeTxtFn = HRESULT(WINAPI*)(HTHEME, HDC, int, int, LPCWSTR, int, DWORD, LPRECT, const DTTOPTS*);

        DwmSetAttrFn setAttr = nullptr;
        DwmExtendFn extendFrame = nullptr;
        OpenThemeFn openTheme = nullptr;
        CloseThemeFn closeTheme = nullptr;
        DrawThemeTxtFn drawThemeTextEx = nullptr;

        static const DwmApi& get() {
            static DwmApi api = []() {
                DwmApi a;
                if (HMODULE hd = LoadLibraryW(L"dwmapi.dll")) {
                    a.setAttr     = reinterpret_cast<DwmSetAttrFn>(GetProcAddress(hd, "DwmSetWindowAttribute"));
                    a.extendFrame = reinterpret_cast<DwmExtendFn>(GetProcAddress(hd, "DwmExtendFrameIntoClientArea"));
                }
                if (HMODULE hu = LoadLibraryW(L"uxtheme.dll")) {
                    a.openTheme       = reinterpret_cast<OpenThemeFn>(GetProcAddress(hu, "OpenThemeData"));
                    a.closeTheme      = reinterpret_cast<CloseThemeFn>(GetProcAddress(hu, "CloseThemeData"));
                    a.drawThemeTextEx = reinterpret_cast<DrawThemeTxtFn>(GetProcAddress(hu, "DrawThemeTextEx"));
                }
                return a;
            }();
            return api;
        }
    };

    static bool isSystemDarkMode() {
        DWORD val = 0, cb = sizeof(val), type = 0;
        if (RegGetValueW(HKEY_CURRENT_USER,
                         L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                         L"AppsUseLightTheme", RRF_RT_REG_DWORD, &type, &val, &cb) == ERROR_SUCCESS) {
            return val == 0;
        }
        return true;
    }

    static bool hasWin11DwmAcrylic() {
        const auto& api = DwmApi::get();
        return api.setAttr != nullptr && api.extendFrame != nullptr &&
               api.openTheme != nullptr && api.drawThemeTextEx != nullptr;
    }

    static bool applyWin11Acrylic(HWND hwnd, bool isDark) {
        const auto& api = DwmApi::get();
        if (!api.setAttr || !api.extendFrame) return false;
        BOOL dark = isDark ? TRUE : FALSE;
        int corner = 2;   // DWMWCP_ROUND (8 DIP native rounded corners + subtle border + shadow)
        int backdrop = 3; // DWMSBT_TRANSIENTWINDOW (Win11 real-time Transient Acrylic)
        MARGINS margins{-1, -1, -1, -1};
        api.setAttr(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        api.setAttr(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &corner, sizeof(corner));
        if (FAILED(api.extendFrame(hwnd, &margins))) return false;
        if (FAILED(api.setAttr(hwnd, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &backdrop, sizeof(backdrop)))) return false;
        return true;
    }

    static void ensureWindowClass(HINSTANCE hInst) {
        static bool registered = false;
        if (registered) return;
        WNDCLASSW wc{};
        wc.lpfnWndProc = wndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClassName;
        RegisterClassW(&wc);
        registered = true;
    }

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        LiquidGlassMenu* self = reinterpret_cast<LiquidGlassMenu*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<LiquidGlassMenu*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
        return self->handleMessage(hwnd, msg, wp, lp);
    }

    static bool isWindowTaskbarOrTray(HWND h) {
        if (!h) return false;
        HWND root = GetAncestor(h, GA_ROOT);
        if (!root) root = h;
        wchar_t cls[128]{};
        if (GetClassNameW(root, cls, static_cast<int>(std::size(cls))) <= 0) return false;
        return wcscmp(cls, L"Shell_TrayWnd") == 0 ||
               wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
               wcscmp(cls, L"NotifyIconOverflowWindow") == 0 ||
               wcscmp(cls, L"TopLevelWindowForOverflowXamlIsland") == 0;
    }

    LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        const bool isSub = (hwnd == subSurf_.hwnd);
        switch (msg) {
            case WM_ERASEBKGND:
                return 1;
            case WM_MOUSEACTIVATE:
                if (isSub) return MA_NOACTIVATE;
                return MA_ACTIVATE;
            case WM_PAINT: {
                PAINTSTRUCT ps{};
                HDC hdc = BeginPaint(hwnd, &ps);
                Surface& sf = isSub ? subSurf_ : mainSurf_;
                if (useNativeAcrylic_ && sf.dc && sf.bits) {
                    BitBlt(hdc, 0, 0, sf.physW, sf.physH, sf.dc, 0, 0, SRCCOPY);
                }
                EndPaint(hwnd, &ps);
                return 0;
            }
            case WM_ACTIVATE:
                if (LOWORD(wp) == WA_INACTIVE) {
                    HWND other = reinterpret_cast<HWND>(lp);
                    if (other != nullptr && (other == subSurf_.hwnd || other == mainSurf_.hwnd)) return 0;
                    POINT pt{};
                    GetCursorPos(&pt);
                    if (isWindowTaskbarOrTray(WindowFromPoint(pt))) {
                        dismissedByTrayMs_ = GetTickCount64();
                    }
                    close();
                }
                return 0;
            case WM_CAPTURECHANGED:
                if (isSub) {
                    if (subPressed_ != -1) {
                        subPressed_ = -1;
                        if (isSubOpen()) renderSubAndPresent();
                    }
                } else {
                    if (mainPressed_ != -1) {
                        mainPressed_ = -1;
                        if (isOpen()) renderMainAndPresent();
                    }
                }
                return 0;
            case WM_KEYDOWN:
                if (wp == VK_ESCAPE) {
                    if (isSubOpen()) {
                        closeSubmenu();
                        openSubIdx_ = -1;
                        if (isOpen()) renderMainAndPresent();
                    } else {
                        close();
                    }
                    return 0;
                }
                break;
            case WM_MOUSEMOVE: {
                double dx = static_cast<short>(LOWORD(lp)) / dpi_;
                double dy = static_cast<short>(HIWORD(lp)) / dpi_;
                if (isSub) {
                    int idx = hitTest(subItems_, dx, dy);
                    if (idx != subHover_) {
                        subHover_ = idx;
                        renderSubAndPresent();
                    }
                    if (!subTrackingLeave_) {
                        TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
                        TrackMouseEvent(&tme);
                        subTrackingLeave_ = true;
                    }
                } else {
                    int idx = hitTest(mainItems_, dx, dy);
                    if (idx != mainHover_) {
                        mainHover_ = idx;
                        if (idx >= 0 && mainItems_[idx].kind == RowKind::Submenu) {
                            int targetSub = mainItems_[idx].subIdx;
                            if (targetSub != openSubIdx_) {
                                openSubmenu(targetSub, idx);
                            }
                        } else if (idx >= 0 && openSubIdx_ != -1) {
                            closeSubmenu();
                            openSubIdx_ = -1;
                        }
                        if (isOpen()) renderMainAndPresent();
                    }
                    if (!mainTrackingLeave_) {
                        TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
                        TrackMouseEvent(&tme);
                        mainTrackingLeave_ = true;
                    }
                }
                return 0;
            }
            case WM_MOUSELEAVE:
                if (isSub) {
                    subTrackingLeave_ = false;
                    if (subHover_ != -1 || subPressed_ != -1) {
                        subHover_ = -1;
                        subPressed_ = -1;
                        if (isSubOpen()) renderSubAndPresent();
                    }
                } else {
                    mainTrackingLeave_ = false;
                    // Keep the parent submenu row highlighted while pointer moves into the open child submenu
                    int keepRow = (openSubIdx_ != -1) ? findMainRowForSub(openSubIdx_) : -1;
                    if (mainHover_ != keepRow || mainPressed_ != -1) {
                        mainHover_ = keepRow;
                        mainPressed_ = -1;
                        if (isOpen()) renderMainAndPresent();
                    }
                }
                return 0;
            case WM_LBUTTONDOWN: {
                double dx = static_cast<short>(LOWORD(lp)) / dpi_;
                double dy = static_cast<short>(HIWORD(lp)) / dpi_;
                if (isSub) {
                    int idx = hitTest(subItems_, dx, dy);
                    if (idx >= 0) {
                        subPressed_ = idx;
                        SetCapture(hwnd);
                        renderSubAndPresent();
                    }
                } else {
                    int idx = hitTest(mainItems_, dx, dy);
                    if (idx >= 0) {
                        if (mainItems_[idx].kind == RowKind::Submenu) {
                            int targetSub = mainItems_[idx].subIdx;
                            if (targetSub != openSubIdx_) {
                                openSubmenu(targetSub, idx);
                                renderMainAndPresent();
                            }
                        } else {
                            mainPressed_ = idx;
                            SetCapture(hwnd);
                            renderMainAndPresent();
                        }
                    } else if (dx < padDip_ || dx > padDip_ + mainCardW_ ||
                               dy < padDip_ || dy > padDip_ + mainCardH_) {
                        close();
                    }
                }
                return 0;
            }
            case WM_LBUTTONUP: {
                double dx = static_cast<short>(LOWORD(lp)) / dpi_;
                double dy = static_cast<short>(HIWORD(lp)) / dpi_;
                if (isSub) {
                    int wasPressed = subPressed_;
                    subPressed_ = -1;
                    if (GetCapture() == hwnd) ReleaseCapture();
                    int idx = hitTest(subItems_, dx, dy);
                    if (idx >= 0 && idx == wasPressed) {
                        UINT cmd = subItems_[idx].cmdId;
                        bool shouldClose = subItems_[idx].closeAfter;
                        auto cb = onAction_;
                        if (shouldClose) {
                            close();
                            if (cb) cb(cmd, true);
                        } else {
                            if (cb) cb(cmd, false);
                            if (isSubOpen()) renderSubAndPresent();
                            if (isOpen()) renderMainAndPresent();
                        }
                    } else if (isSubOpen()) {
                        renderSubAndPresent();
                    }
                } else {
                    int wasPressed = mainPressed_;
                    mainPressed_ = -1;
                    if (GetCapture() == hwnd) ReleaseCapture();
                    int idx = hitTest(mainItems_, dx, dy);
                    if (idx >= 0 && idx == wasPressed) {
                        UINT cmd = mainItems_[idx].cmdId;
                        bool shouldClose = mainItems_[idx].closeAfter;
                        auto cb = onAction_;
                        if (shouldClose) {
                            close();
                            if (cb) cb(cmd, true);
                        } else {
                            if (cb) cb(cmd, false);
                            if (isOpen()) renderMainAndPresent();
                        }
                    } else if (isOpen()) {
                        renderMainAndPresent();
                    }
                }
                return 0;
            }
            case WM_RBUTTONUP:
                close();
                return 0;
            case WM_NCDESTROY:
                if (hwnd == subSurf_.hwnd) subSurf_.hwnd = nullptr;
                else if (hwnd == mainSurf_.hwnd) mainSurf_.hwnd = nullptr;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    int findMainRowForSub(int subIdx) const {
        for (int i = 0; i < static_cast<int>(mainItems_.size()); ++i) {
            if (mainItems_[i].kind == RowKind::Submenu && mainItems_[i].subIdx == subIdx) return i;
        }
        return -1;
    }

    static int hitTest(const std::vector<MenuRow>& rows, double dipX, double dipY) {
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& it = rows[i];
            if (dipX >= it.x && dipX <= it.x + it.w && dipY >= it.y && dipY <= it.y + it.h) {
                return i;
            }
        }
        return -1;
    }

    void buildMainLayout(bool isEnglish) {
        mainItems_.clear();
        mainDividers_.clear();

        mainCardW_ = isEnglish ? 228.0 : 212.0;
        const double ox = padDip_;
        const double oy = padDip_;
        const double itemX = ox + PAD_H;
        const double itemW = mainCardW_ - PAD_H * 2.0;
        double y = oy + PAD_V;

        auto addRow = [&](RowKind kind, IconId icon, UINT cmdId, int val, int subIdx, bool closeAfter,
                          const wchar_t* zh, const wchar_t* en) {
            mainItems_.push_back({itemX, y, itemW, ROW_H, kind, icon, cmdId, val, subIdx, closeAfter, zh, en});
            y += ROW_H;
        };
        auto addDiv = [&]() {
            mainDividers_.push_back(y + 4.0);
            y += 9.0;
        };

        // Group 1: Appearance & Behavior submenus (exact TranslucentTB hierarchy)
        addRow(RowKind::Submenu, IconId::Cat,    0, 0, 0, false, L"猫咪花色",   L"Cat Coat");
        addRow(RowKind::Submenu, IconId::Size,   0, 0, 1, false, L"猫咪尺寸",   L"Cat Size");
        addRow(RowKind::Submenu, IconId::Cursor, 0, 0, 2, false, L"指针样式",   L"Cursor Style");
        addRow(RowKind::Submenu, IconId::Yarn,   0, 0, 3, false, L"拖动毛线球", L"Drag Yarn Ball");
        addRow(RowKind::Submenu, IconId::Follow, 0, 0, 6, false, L"跟随指针速度", L"Follow Speed");
        addRow(RowKind::Submenu, IconId::Fps,    0, 0, 4, false, L"刷新率上限", L"Frame Rate Cap");

        addDiv();

        // Group 2: Checkmark toggles (exact TranslucentTB checkmark rows)
        addRow(RowKind::Toggle, IconId::None, ids_.autoFs,      0, -1, true, L"全屏/游戏自动静默",     L"Auto-Pause in Fullscreen");
        addRow(RowKind::Toggle, IconId::None, ids_.funAnims,    1, -1, true, L"趣味互动彩蛋",          L"Playful Animations");
        addRow(RowKind::Toggle, IconId::None, ids_.textFade,    2, -1, true, L"选字/输入时自动半透明", L"Auto-Fade on Text Select");
        addRow(RowKind::Toggle, IconId::None, ids_.hideCapture, 3, -1, true, L"截图/录屏时隐藏",       L"Hide from Screen Capture");
        addRow(RowKind::Toggle, IconId::None, ids_.autoStart,   4, -1, true, L"开机自启动",            L"Launch at Startup");

        addDiv();

        // Group 3: Language submenu + Pause + Exit (exact TranslucentTB footer style)
        addRow(RowKind::Submenu, IconId::Globe, 0,                0,  5, false, L"语言 / Language", L"Language / 语言");
        addRow(RowKind::Action,  IconId::Pause, ids_.togglePause, 0, -1, true,  L"暂停猫猫",        L"Pause Cat");
        addRow(RowKind::Action,  IconId::Exit,  ids_.exitApp,     1, -1, true,  L"退出",            L"Exit");

        y += PAD_V;
        mainCardH_ = y - oy;
    }

    void buildSubLayout(int subIdx, bool isEnglish) {
        subItems_.clear();
        subDividers_.clear();

        struct SubOpt { UINT cmdId; int val; const wchar_t* zh; const wchar_t* en; };
        std::vector<SubOpt> opts;
        double wDip = 148.0;

        switch (subIdx) {
            case 0: // Cat Coat
                wDip = isEnglish ? 136.0 : 126.0;
                opts = {
                    {ids_.coatBlack,    0, L"黑猫",   L"Black"},
                    {ids_.coatOrange,   1, L"橘猫",   L"Orange"},
                    {ids_.coatCalico,   2, L"三花猫", L"Calico"},
                    {ids_.coatJianzhou, 3, L"简州猫", L"Jianzhou"},
                };
                break;
            case 1: // Cat Size
                wDip = isEnglish ? 124.0 : 104.0;
                opts = {
                    {ids_.sizeSmall,   55, L"小", L"Small"},
                    {ids_.sizeMedium,  78, L"中", L"Medium"},
                    {ids_.sizeLarge,  116, L"大", L"Large"},
                };
                break;
            case 2: // Cursor Style
                wDip = isEnglish ? 206.0 : 192.0;
                opts = {
                    {ids_.curCatnip,       0, L"绿色逗猫棒 (弹性)", L"Catnip Wand (Flex)"},
                    {ids_.curCatnipStatic, 2, L"绿色逗猫棒 (静态)", L"Catnip Wand (Static)"},
                    {ids_.curLaserDot,     3, L"小红点激光笔",      L"Red Laser Dot"},
                    {ids_.curNative,       1, L"保留系统指针",      L"Native Windows Cursor"},
                };
                break;
            case 3: // Drag Yarn Ball
                wDip = isEnglish ? 200.0 : 186.0;
                opts = {
                    {ids_.yarnHideFile, 1, L"拖动文件时隐藏", L"Hide on File Drag"},
                    {ids_.yarnAlways,   0, L"始终显示",       L"Always Show"},
                    {ids_.yarnOff,      2, L"仅伸爪推动",     L"Off (Push Pose Only)"},
                };
                break;
            case 6: // Follow Speed
                wDip = isEnglish ? 188.0 : 174.0;
                opts = {
                    {ids_.followStandard, 0, L"标准（默认）", L"Standard (Default)"},
                    {ids_.followFast,     1, L"快速（2×）", L"Fast (2×)"},
                    {ids_.followClassic,  2, L"经典跟手（v1.0.0）", L"Classic (v1.0.0)"},
                };
                break;
            case 4: // FPS Cap
                wDip = isEnglish ? 170.0 : 148.0;
                opts = {
                    {ids_.fpsAuto,  0, L"自动高刷", L"Auto (Adaptive)"},
                    {ids_.fps60,   60, L"60 FPS",  L"60 FPS"},
                    {ids_.fps30,   30, L"30 FPS",  L"30 FPS"},
                };
                break;
            case 5: // Language
                wDip = isEnglish ? 162.0 : 144.0;
                opts = {
                    {ids_.langAuto, 0, L"跟随系统", L"Auto (System)"},
                    {ids_.langZh,   1, L"简体中文", L"简体中文"},
                    {ids_.langEn,   2, L"English",  L"English"},
                };
                break;
            default:
                break;
        }

        subCardW_ = wDip;
        const double ox = padDip_;
        const double oy = padDip_;
        const double itemX = ox + PAD_H;
        const double itemW = subCardW_ - PAD_H * 2.0;
        double y = oy + PAD_V;

        for (const auto& o : opts) {
            subItems_.push_back({itemX, y, itemW, ROW_H, RowKind::Radio, IconId::None, o.cmdId, o.val, subIdx, true, o.zh, o.en});
            y += ROW_H;
        }
        y += PAD_V;
        subCardH_ = y - oy;
    }

    void closeSubmenu() {
        destroySurface(subSurf_);
        subItems_.clear();
        subDividers_.clear();
        subHover_ = -1;
        subPressed_ = -1;
        subTrackingLeave_ = false;
    }

    void openSubmenu(int subIdx, int parentRowIdx) {
        closeSubmenu();
        if (!isOpen() || parentRowIdx < 0 || parentRowIdx >= static_cast<int>(mainItems_.size())) return;

        State st = getState_ ? getState_() : State{};
        openSubIdx_ = subIdx;
        buildSubLayout(subIdx, st.isEnglish);

        int physW = std::max(64, static_cast<int>(std::lround((subCardW_ + padDip_ * 2.0) * dpi_)));
        int physH = std::max(64, static_cast<int>(std::lround((subCardH_ + padDip_ * 2.0) * dpi_)));
        int cardPhysW = static_cast<int>(std::lround(subCardW_ * dpi_));
        int cardPhysH = static_cast<int>(std::lround(subCardH_ * dpi_));
        int padPhys   = static_cast<int>(std::lround(padDip_ * dpi_));
        int mainCardLeft = mainSurf_.winX + padPhys;
        int mainCardRight = mainCardLeft + static_cast<int>(std::lround(mainCardW_ * dpi_));
        int gapPx = static_cast<int>(std::lround(2.0 * dpi_));
        int margin = static_cast<int>(std::lround(8.0 * dpi_));

        // Prefer opening to the LEFT when near right screen edge (exact TranslucentTB bottom-right behavior!)
        int subCardLeft = mainCardLeft - cardPhysW - gapPx;
        if (subCardLeft < workRect_.left + margin) {
            int rightCandidate = mainCardRight + gapPx;
            if (rightCandidate + cardPhysW <= workRect_.right - margin) {
                subCardLeft = rightCandidate;
            } else {
                subCardLeft = static_cast<int>(workRect_.left) + margin;
            }
        }

        // Align first submenu row with hovered parent row
        const auto& prow = mainItems_[parentRowIdx];
        int rowTopScreen = mainSurf_.winY + static_cast<int>(std::lround(prow.y * dpi_));
        int subCardTop = rowTopScreen - static_cast<int>(std::lround(PAD_V * dpi_));
        subCardTop = std::clamp(subCardTop, static_cast<int>(workRect_.top) + margin,
                                std::max(static_cast<int>(workRect_.top) + margin,
                                         static_cast<int>(workRect_.bottom) - cardPhysH - margin));

        subSurf_.winX = subCardLeft - padPhys;
        subSurf_.winY = subCardTop - padPhys;
        subSurf_.physW = physW;
        subSurf_.physH = physH;
        subSurf_.isSub = true;

        DWORD ex = (useNativeAcrylic_ ? 0u : WS_EX_LAYERED) | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
        subSurf_.hwnd = CreateWindowExW(
            ex, kClassName, L"CatCursorSubMenu",
            WS_POPUP,
            subSurf_.winX, subSurf_.winY, physW, physH,
            mainSurf_.hwnd, nullptr, hInst_, this);
        if (!subSurf_.hwnd) {
            openSubIdx_ = -1;
            return;
        }
        if (useNativeAcrylic_) {
            applyWin11Acrylic(subSurf_.hwnd, darkTheme_);
        }
        if (excludeCapture_) {
            SetWindowDisplayAffinity(subSurf_.hwnd, 0x00000011u);
        }
        if (!createSurfaceBuffers(subSurf_, physW, physH)) {
            closeSubmenu();
            openSubIdx_ = -1;
            return;
        }

        renderSubAndPresent();
        if (showVisible_) {
            ShowWindow(subSurf_.hwnd, SW_SHOWNOACTIVATE);
            if (useNativeAcrylic_) {
                InvalidateRect(subSurf_.hwnd, nullptr, FALSE);
                UpdateWindow(subSurf_.hwnd);
            }
        }
    }

    bool createSharedResources(HWND themeHwnd) {
        releaseSharedResources();
        HDC scr = GetDC(nullptr);
        textDC_ = CreateCompatibleDC(scr);
        ReleaseDC(nullptr, scr);
        if (!textDC_) return false;

        const auto& api = DwmApi::get();
        if (api.openTheme) {
            hTheme_ = api.openTheme(themeHwnd, L"Window");
            if (!hTheme_ && themeHwnd) hTheme_ = api.openTheme(nullptr, L"Window");
        }
        fontMenu_ = CreateFontW(
            -static_cast<int>(std::lround(12.2 * dpi_)), 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        return fontMenu_ != nullptr;
    }

    void releaseSharedResources() {
        const auto& api = DwmApi::get();
        if (hTheme_ && api.closeTheme) {
            api.closeTheme(hTheme_);
            hTheme_ = nullptr;
        }
        if (fontMenu_) { DeleteObject(fontMenu_); fontMenu_ = nullptr; }
        if (textDC_) {
            if (oldTextBmp_) SelectObject(textDC_, oldTextBmp_);
            DeleteDC(textDC_);
            textDC_ = nullptr;
            oldTextBmp_ = nullptr;
        }
        if (textDib_) { DeleteObject(textDib_); textDib_ = nullptr; }
        textBits_ = nullptr;
        textW_ = textH_ = 0;
    }

    bool ensureTextScratch(int w, int h) {
        if (textDib_ && textW_ >= w && textH_ >= h) return true;
        if (textDC_ && oldTextBmp_) { SelectObject(textDC_, oldTextBmp_); oldTextBmp_ = nullptr; }
        if (textDib_) { DeleteObject(textDib_); textDib_ = nullptr; }
        textBits_ = nullptr;
        textW_ = std::max(w, textW_);
        textH_ = std::max(h, textH_);
        HDC scr = GetDC(nullptr);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = textW_;
        bi.bmiHeader.biHeight = -textH_;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* ptr = nullptr;
        textDib_ = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &ptr, nullptr, 0);
        ReleaseDC(nullptr, scr);
        if (!textDib_ || !ptr) return false;
        oldTextBmp_ = SelectObject(textDC_, textDib_);
        textBits_ = static_cast<uint32_t*>(ptr);
        return true;
    }

    bool createSurfaceBuffers(Surface& sf, int w, int h) {
        releaseSurfaceBuffers(sf);
        HDC scr = GetDC(nullptr);
        sf.dc = CreateCompatibleDC(scr);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* ptr = nullptr;
        sf.dib = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &ptr, nullptr, 0);
        ReleaseDC(nullptr, scr);
        if (!sf.dc || !sf.dib || !ptr) {
            releaseSurfaceBuffers(sf);
            return false;
        }
        sf.oldBmp = SelectObject(sf.dc, sf.dib);
        sf.bits = static_cast<uint32_t*>(ptr);
        sf.physW = w;
        sf.physH = h;
        sf.canvas.resize(w, h, sf.bits);
        return ensureTextScratch(w, h);
    }

    void releaseSurfaceBuffers(Surface& sf) {
        if (sf.dc) {
            if (sf.oldBmp) SelectObject(sf.dc, sf.oldBmp);
            DeleteDC(sf.dc);
            sf.dc = nullptr;
            sf.oldBmp = nullptr;
        }
        if (sf.dib) { DeleteObject(sf.dib); sf.dib = nullptr; }
        sf.bits = nullptr;
        sf.canvas.resize(0, 0, nullptr);
    }

    void destroySurface(Surface& sf) {
        if (sf.hwnd) {
            HWND h = sf.hwnd;
            sf.hwnd = nullptr;
            DestroyWindow(h);
        }
        releaseSurfaceBuffers(sf);
    }

    static void traceRoundRect(Canvas2D& c, double x, double y, double w, double h, double r) {
        r = std::min(r, std::min(w, h) * 0.5);
        c.beginPath();
        c.moveTo(x + r, y);
        c.lineTo(x + w - r, y);
        c.arc(x + w - r, y + r, r, -PI * 0.5, 0.0);
        c.lineTo(x + w, y + h - r);
        c.arc(x + w - r, y + h - r, r, 0.0, PI * 0.5);
        c.lineTo(x + r, y + h);
        c.arc(x + r, y + h - r, r, PI * 0.5, PI);
        c.lineTo(x, y + r);
        c.arc(x + r, y + r, r, PI, PI * 1.5);
        c.closePath();
    }

    void drawTextAA(Surface& sf, const wchar_t* text, double dipX, double dipY, double dipW, double dipH,
                    RGBA col, UINT alignFlags) {
        if (!text || !text[0] || !textDC_ || !textBits_ || !sf.bits || !fontMenu_) return;
        if (!ensureTextScratch(sf.physW, sf.physH)) return;

        int rx0 = std::clamp(static_cast<int>(std::floor(dipX * dpi_)) - 2, 0, sf.physW);
        int ry0 = std::clamp(static_cast<int>(std::floor(dipY * dpi_)) - 2, 0, sf.physH);
        int rx1 = std::clamp(static_cast<int>(std::ceil((dipX + dipW) * dpi_)) + 2, 0, sf.physW);
        int ry1 = std::clamp(static_cast<int>(std::ceil((dipY + dipH) * dpi_)) + 2, 0, sf.physH);
        if (rx1 <= rx0 || ry1 <= ry0) return;

        for (int y = ry0; y < ry1; ++y) {
            std::memset(textBits_ + static_cast<size_t>(y) * textW_ + rx0, 0, static_cast<size_t>(rx1 - rx0) * 4);
        }

        RECT rc{
            static_cast<LONG>(std::lround(dipX * dpi_)),
            static_cast<LONG>(std::lround(dipY * dpi_)),
            static_cast<LONG>(std::lround((dipX + dipW) * dpi_)),
            static_cast<LONG>(std::lround((dipY + dipH) * dpi_))
        };

        const auto& api = DwmApi::get();
        HGDIOBJ oldF = SelectObject(textDC_, fontMenu_);
        bool usedTheme = false;
        if (hTheme_ && api.drawThemeTextEx) {
            DTTOPTS opt{};
            opt.dwSize = sizeof(opt);
            opt.dwFlags = DTT_COMPOSITED | DTT_TEXTCOLOR;
            opt.crText = RGB(col.r, col.g, col.b);
            usedTheme = SUCCEEDED(api.drawThemeTextEx(
                hTheme_, textDC_, 0, 0, text, -1,
                DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | alignFlags, &rc, &opt));
        }
        if (!usedTheme) {
            SetBkMode(textDC_, TRANSPARENT);
            SetTextColor(textDC_, RGB(255, 255, 255));
            DrawTextW(textDC_, text, -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | alignFlags);
        }
        SelectObject(textDC_, oldF);
        GdiFlush();

        const uint32_t mulA = col.a;
        for (int y = ry0; y < ry1; ++y) {
            uint32_t* dstRow = sf.bits + static_cast<size_t>(y) * sf.physW;
            const uint32_t* srcRow = textBits_ + static_cast<size_t>(y) * textW_;
            for (int x = rx0; x < rx1; ++x) {
                uint32_t sp = srcRow[x];
                uint32_t sa = usedTheme ? ((sp >> 24) & 0xFFu) : ((sp >> 8) & 0xFFu);
                if (sa == 0) continue;
                uint32_t effA = (sa * mulA + 127u) / 255u;
                if (effA == 0) continue;

                uint32_t sr, sg, sb;
                if (usedTheme) {
                    sr = (((sp >> 16) & 0xFFu) * mulA + 127u) / 255u;
                    sg = (((sp >> 8)  & 0xFFu) * mulA + 127u) / 255u;
                    sb = ((sp         & 0xFFu) * mulA + 127u) / 255u;
                } else {
                    sr = (col.r * effA + 127u) / 255u;
                    sg = (col.g * effA + 127u) / 255u;
                    sb = (col.b * effA + 127u) / 255u;
                }
                uint32_t dst = dstRow[x];
                uint32_t inv = 255u - effA;
                uint32_t oa  = std::min(255u, effA + (((dst >> 24) & 0xFFu) * inv + 127u) / 255u);
                uint32_t or_ = std::min(255u, sr   + (((dst >> 16) & 0xFFu) * inv + 127u) / 255u);
                uint32_t og  = std::min(255u, sg   + (((dst >> 8)  & 0xFFu) * inv + 127u) / 255u);
                uint32_t ob  = std::min(255u, sb   + ((dst         & 0xFFu) * inv + 127u) / 255u);
                dstRow[x] = (oa << 24) | (or_ << 16) | (og << 8) | ob;
            }
        }
    }

    bool isRowActive(const MenuRow& it, const State& st) const {
        if (it.kind == RowKind::Toggle) {
            switch (it.val) {
                case 0: return st.autoPauseFs;
                case 1: return st.funAnims;
                case 2: return st.textFade;
                case 3: return st.hideCapture;
                case 4: return st.autoStart;
            }
        } else if (it.kind == RowKind::Radio) {
            switch (it.subIdx) {
                case 0: return st.coat == it.val;
                case 1: return st.sizeVal == it.val;
                case 2: return st.cursorStyle == it.val;
                case 3: return st.yarnMode == it.val;
                case 4: return st.fpsCap == it.val;
                case 5: return st.langMode == it.val;
                case 6: return st.followSpeed == it.val;
            }
        }
        return false;
    }

    // Crisp 1.2px monochrome Windows 11 Segoe Fluent Icons style vector glyphs (matching TranslucentTB!)
    static void drawFluentIcon(Canvas2D& c, IconId id, double cx, double cy, RGBA col, bool userPaused) {
        c.setStrokeStyle(col);
        c.setFillStyle(col);
        c.setLineWidth(1.22);
        switch (id) {
            case IconId::Cat: {
                // Minimalist cat-head contour with pointy ears + two tiny dot eyes
                c.beginPath();
                c.moveTo(cx - 5.2, cy + 0.4);
                c.lineTo(cx - 4.8, cy - 5.2);
                c.lineTo(cx - 1.6, cy - 2.6);
                c.lineTo(cx + 1.6, cy - 2.6);
                c.lineTo(cx + 4.8, cy - 5.2);
                c.lineTo(cx + 5.2, cy + 0.4);
                c.quadraticCurveTo(cx + 5.2, cy + 5.2, cx, cy + 5.2);
                c.quadraticCurveTo(cx - 5.2, cy + 5.2, cx - 5.2, cy + 0.4);
                c.closePath();
                c.stroke();
                c.beginPath();
                c.arc(cx - 1.9, cy + 1.0, 0.85, 0.0, TAU);
                c.arc(cx + 1.9, cy + 1.0, 0.85, 0.0, TAU);
                c.fill();
                break;
            }
            case IconId::Size: {
                // Diagonal double arrow ⤢ (matching TranslucentTB's maximize/size icon)
                c.beginPath();
                c.moveTo(cx - 4.5, cy + 4.5); c.lineTo(cx + 4.5, cy - 4.5);
                c.moveTo(cx + 0.8, cy - 4.5); c.lineTo(cx + 4.5, cy - 4.5); c.lineTo(cx + 4.5, cy - 0.8);
                c.moveTo(cx - 0.8, cy + 4.5); c.lineTo(cx - 4.5, cy + 4.5); c.lineTo(cx - 4.5, cy + 0.8);
                c.stroke();
                break;
            }
            case IconId::Cursor: {
                // Crisp pointer outline
                c.beginPath();
                c.moveTo(cx - 3.6, cy - 5.2);
                c.lineTo(cx - 3.6, cy + 4.6);
                c.lineTo(cx - 0.8, cy + 2.2);
                c.lineTo(cx + 1.4, cy + 5.4);
                c.lineTo(cx + 3.0, cy + 4.5);
                c.lineTo(cx + 0.9, cy + 1.4);
                c.lineTo(cx + 4.4, cy + 1.1);
                c.closePath();
                c.stroke();
                break;
            }
            case IconId::Yarn: {
                // Minimalist yarn ball circle + curved strands
                c.beginPath(); c.arc(cx, cy, 5.2, 0.0, TAU); c.stroke();
                c.beginPath();
                c.moveTo(cx - 4.0, cy - 2.6); c.quadraticCurveTo(cx, cy - 0.4, cx + 4.4, cy - 1.6);
                c.moveTo(cx - 4.5, cy + 1.2); c.quadraticCurveTo(cx + 0.2, cy + 2.8, cx + 3.8, cy + 2.4);
                c.stroke();
                break;
            }
            case IconId::Follow: {
                c.beginPath();
                for (double x : {cx - 5.0, cx}) {
                    c.moveTo(x, cy - 4.0);
                    c.lineTo(x + 4.0, cy);
                    c.lineTo(x, cy + 4.0);
                }
                c.stroke();
                break;
            }
            case IconId::Fps: {
                // Minimalist speedometer / refresh gauge arc + needle
                c.beginPath();
                c.arc(cx, cy + 1.0, 5.4, PI * 0.85, TAU + PI * 0.15);
                c.stroke();
                c.beginPath();
                c.moveTo(cx, cy + 1.2);
                c.lineTo(cx + 3.0, cy - 2.2);
                c.stroke();
                c.beginPath(); c.arc(cx, cy + 1.2, 1.0, 0.0, TAU); c.fill();
                break;
            }
            case IconId::Globe: {
                // Minimalist globe (circle + equator + vertical meridian curves)
                c.beginPath(); c.arc(cx, cy, 5.4, 0.0, TAU); c.stroke();
                c.beginPath();
                c.moveTo(cx - 5.2, cy); c.lineTo(cx + 5.2, cy);
                c.moveTo(cx, cy - 5.3); c.quadraticCurveTo(cx - 3.2, cy, cx, cy + 5.3);
                c.moveTo(cx, cy - 5.3); c.quadraticCurveTo(cx + 3.2, cy, cx, cy + 5.3);
                c.stroke();
                break;
            }
            case IconId::Pause: {
                if (userPaused) {
                    // Clean play triangle (Resume)
                    c.beginPath();
                    c.moveTo(cx - 3.2, cy - 4.6);
                    c.lineTo(cx + 4.4, cy);
                    c.lineTo(cx - 3.2, cy + 4.6);
                    c.closePath();
                    c.stroke();
                } else {
                    // Clean pause bars ||
                    c.beginPath();
                    c.moveTo(cx - 2.4, cy - 4.4); c.lineTo(cx - 2.4, cy + 4.4);
                    c.moveTo(cx + 2.4, cy - 4.4); c.lineTo(cx + 2.4, cy + 4.4);
                    c.stroke();
                }
                break;
            }
            case IconId::Exit: {
                // Classic Fluent power icon ⏻ (exact match to TranslucentTB bottom row!)
                c.beginPath();
                c.arc(cx, cy + 0.6, 4.9, -PI * 0.30, PI * 1.30);
                c.stroke();
                c.beginPath();
                c.moveTo(cx, cy - 5.4);
                c.lineTo(cx, cy - 0.5);
                c.stroke();
                break;
            }
            default:
                break;
        }
    }

    static void drawCheckmark(Canvas2D& c, double cx, double cy, RGBA col) {
        c.setStrokeStyle(col);
        c.setLineWidth(1.3);
        c.beginPath();
        c.moveTo(cx - 4.0, cy + 0.2);
        c.lineTo(cx - 1.2, cy + 3.0);
        c.lineTo(cx + 4.2, cy - 2.9);
        c.stroke();
    }

    static void drawChevron(Canvas2D& c, double cx, double cy, RGBA col) {
        c.setStrokeStyle(col);
        c.setLineWidth(1.15);
        c.beginPath();
        c.moveTo(cx - 2.0, cy - 3.6);
        c.lineTo(cx + 1.8, cy);
        c.lineTo(cx - 2.0, cy + 3.6);
        c.stroke();
    }

    void renderSurface(Surface& sf, const std::vector<MenuRow>& rows, const std::vector<double>& divs,
                       double cardW, double cardH, int hoverIdx, int pressedIdx, const State& st, bool isSub) {
        if (!sf.bits) return;
        std::memset(sf.bits, 0, static_cast<size_t>(sf.physW) * sf.physH * 4);
        auto& c = sf.canvas;
        c.resetState();
        c.save();
        c.scale(dpi_, dpi_);

        const double cx = padDip_, cy = padDip_;

        if (!useNativeAcrylic_) {
            // Win10/Win7 fallback & offline preview: clean TranslucentTB dark/light frosted surface
            for (int s = 4; s >= 1; --s) {
                double spread = s * 2.0;
                double dy = s * 1.0;
                double alpha = (darkTheme_ ? 0.11 : 0.045) * (5.0 - s) / 4.0;
                c.setFillStyle(RGBA::fromFloatAlpha(0, 0, 0, alpha));
                traceRoundRect(c, cx - spread * 0.5, cy + dy - spread * 0.15, cardW + spread, cardH + spread * 0.7, CARD_R + spread * 0.25);
                c.fill();
            }
            traceRoundRect(c, cx, cy, cardW, cardH, CARD_R);
            c.setFillStyle(darkTheme_ ? RGBA::fromFloatAlpha(38, 39, 42, 0.93)
                                      : RGBA::fromFloatAlpha(249, 249, 251, 0.94));
            c.fill();
            traceRoundRect(c, cx + 0.5, cy + 0.5, cardW - 1.0, cardH - 1.0, CARD_R - 0.5);
            c.setStrokeStyle(darkTheme_ ? RGBA::fromFloatAlpha(255, 255, 255, 0.085)
                                        : RGBA::fromFloatAlpha(0, 0, 0, 0.085));
            c.setLineWidth(1.0);
            c.stroke();
        }
        // When useNativeAcrylic_ == true, background stays alpha=0 so DWM's live 120Hz real-time
        // Transient Acrylic + native 8px rounded corners + native 1px Fluent border + shadow shine through!

        const RGBA colText    = darkTheme_ ? RGBA::fromFloatAlpha(246, 246, 248, 0.96) : RGBA::fromFloatAlpha(24, 24, 27, 0.94);
        const RGBA colIcon    = darkTheme_ ? RGBA::fromFloatAlpha(232, 234, 238, 0.88) : RGBA::fromFloatAlpha(38, 40, 46, 0.86);
        const RGBA colChevron = darkTheme_ ? RGBA::fromFloatAlpha(210, 214, 220, 0.65) : RGBA::fromFloatAlpha(76, 80, 88, 0.65);
        const RGBA colHover   = darkTheme_ ? RGBA::fromFloatAlpha(255, 255, 255, 0.068): RGBA::fromFloatAlpha(0, 0, 0, 0.045);
        const RGBA colPress   = darkTheme_ ? RGBA::fromFloatAlpha(255, 255, 255, 0.105): RGBA::fromFloatAlpha(0, 0, 0, 0.075);
        const RGBA colDiv     = darkTheme_ ? RGBA::fromFloatAlpha(255, 255, 255, 0.08) : RGBA::fromFloatAlpha(0, 0, 0, 0.075);

        // 1px Fluent full-width horizontal separators
        for (double dy : divs) {
            c.setFillStyle(colDiv);
            c.beginPath();
            c.moveTo(cx + 1.0, dy);
            c.lineTo(cx + cardW - 1.0, dy);
            c.lineTo(cx + cardW - 1.0, dy + 0.9);
            c.lineTo(cx + 1.0, dy + 0.9);
            c.closePath();
            c.fill();
        }

        // Menu items
        const double gutterW = isSub ? 28.0 : 34.0;
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& it = rows[i];
            bool openParent = (!isSub && it.kind == RowKind::Submenu && it.subIdx == openSubIdx_);
            bool hovered = (i == hoverIdx) || openParent;
            bool pressed = (i == pressedIdx);

            if (pressed || hovered) {
                traceRoundRect(c, it.x, it.y + 1.0, it.w, it.h - 2.0, 4.0);
                c.setFillStyle(pressed ? colPress : colHover);
                c.fill();
            }

            double iconCx = it.x + (isSub ? 14.0 : 17.0);
            double iconCy = it.y + it.h * 0.5;
            if (it.kind == RowKind::Toggle) {
                if (isRowActive(it, st)) {
                    drawCheckmark(c, iconCx, iconCy, colIcon);
                }
            } else if (it.kind == RowKind::Radio) {
                if (isRowActive(it, st)) {
                    c.setFillStyle(colIcon);
                    c.beginPath();
                    c.arc(iconCx, iconCy, 2.25, 0.0, TAU);
                    c.fill();
                }
            } else if (it.icon != IconId::None) {
                drawFluentIcon(c, it.icon, iconCx, iconCy, colIcon, st.userPaused);
            }

            if (it.kind == RowKind::Submenu) {
                drawChevron(c, it.x + it.w - 13.0, iconCy, colChevron);
            }

            const wchar_t* lbl = st.isEnglish ? it.labelEn : it.labelZh;
            if (it.kind == RowKind::Action && it.val == 0) {
                lbl = st.userPaused ? (st.isEnglish ? L"Resume Cat" : L"恢复猫猫")
                                    : (st.isEnglish ? L"Pause Cat"  : L"暂停猫猫");
            }
            double rightPad = (it.kind == RowKind::Submenu) ? 24.0 : 10.0;
            drawTextAA(sf, lbl, it.x + gutterW, it.y, it.w - gutterW - rightPad, it.h, colText, DT_LEFT);
        }

        c.restore();
    }

    void presentSurface(Surface& sf) {
        if (!sf.hwnd || !sf.dc || !sf.bits) return;
        if (useNativeAcrylic_) {
            if (IsWindowVisible(sf.hwnd)) {
                InvalidateRect(sf.hwnd, nullptr, FALSE);
                UpdateWindow(sf.hwnd);
            }
        } else {
            POINT ptDst{sf.winX, sf.winY};
            POINT ptSrc{0, 0};
            SIZE sz{sf.physW, sf.physH};
            BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            UpdateLayeredWindow(sf.hwnd, nullptr, &ptDst, &sz, sf.dc, &ptSrc, 0, &bf, ULW_ALPHA);
        }
    }

    void renderMainAndPresent() {
        if (!mainSurf_.hwnd || !getState_) return;
        renderSurface(mainSurf_, mainItems_, mainDividers_, mainCardW_, mainCardH_, mainHover_, mainPressed_, getState_(), false);
        presentSurface(mainSurf_);
    }

    void renderSubAndPresent() {
        if (!subSurf_.hwnd || !getState_) return;
        renderSurface(subSurf_, subItems_, subDividers_, subCardW_, subCardH_, subHover_, subPressed_, getState_(), true);
        presentSurface(subSurf_);
    }

    HINSTANCE hInst_ = nullptr;
    HTHEME hTheme_ = nullptr;
    CmdIds ids_{};
    StateGetter getState_;
    ActionCallback onAction_;
    RECT workRect_{};
    bool excludeCapture_ = false;
    bool useNativeAcrylic_ = false;
    bool showVisible_ = true;

    double dpi_ = 1.0;
    double padDip_ = 0.0;
    double mainCardW_ = 212.0, mainCardH_ = 400.0;
    double subCardW_  = 148.0, subCardH_  = 130.0;
    bool darkTheme_ = true;

    Surface mainSurf_;
    Surface subSurf_;
    std::vector<MenuRow> mainItems_;
    std::vector<double> mainDividers_;
    std::vector<MenuRow> subItems_;
    std::vector<double> subDividers_;

    int mainHover_ = -1, mainPressed_ = -1;
    int subHover_  = -1, subPressed_  = -1;
    int openSubIdx_ = -1;
    bool mainTrackingLeave_ = false;
    bool subTrackingLeave_ = false;
    ULONGLONG dismissedByTrayMs_ = 0;

    HDC textDC_ = nullptr;
    HBITMAP textDib_ = nullptr;
    HGDIOBJ oldTextBmp_ = nullptr;
    uint32_t* textBits_ = nullptr;
    int textW_ = 0, textH_ = 0;
    HFONT fontMenu_ = nullptr;
};

} // namespace cat
