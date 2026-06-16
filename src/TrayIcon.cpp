#include "TrayIcon.h"

#include "AppIcon.h"
#include "CameraSelection.h"

#include <shellapi.h>

#include <string>

namespace webcam_qr {

namespace {

constexpr char kTrayWindowClassName[] = "WebcamQRKeyboardTrayWindow";
constexpr char kTrayWindowTitle[] = "WebcamQRKeyboard";
constexpr UINT kTrayIconId = 1;

void setLastErrorValue(DWORD& target) {
    target = GetLastError();
    if (target == ERROR_SUCCESS) {
        target = ERROR_GEN_FAILURE;
    }
}

DWORD notificationFlags(NotificationLevel level) {
    switch (level) {
    case NotificationLevel::Warning:
        return NIIF_WARNING;
    case NotificationLevel::Error:
        return NIIF_ERROR;
    case NotificationLevel::Info:
    default:
        return NIIF_INFO;
    }
}

} // namespace

TrayIcon::~TrayIcon() {
    remove();

    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }

    if (instance_ != nullptr) {
        UnregisterClassA(kTrayWindowClassName, instance_);
    }
}

bool TrayIcon::create(HINSTANCE instance) {
    instance_ = instance;

    if (!createHiddenWindow(instance_)) {
        return false;
    }

    return addIcon();
}

bool TrayIcon::createHiddenWindow(HINSTANCE instance) {
    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = TrayIcon::windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = kTrayWindowClassName;

    if (!RegisterClassExA(&windowClass)) {
        const DWORD error = GetLastError();
        if (error != ERROR_CLASS_ALREADY_EXISTS) {
            lastError_ = error;
            return false;
        }
    }

    hwnd_ = CreateWindowExA(
        0,
        kTrayWindowClassName,
        kTrayWindowTitle,
        WS_OVERLAPPED,
        0,
        0,
        0,
        0,
        nullptr,
        nullptr,
        instance,
        this);

    if (hwnd_ == nullptr) {
        setLastErrorValue(lastError_);
        return false;
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

bool TrayIcon::addIcon() {
    icon_ = createAppIcon(GetSystemMetrics(SM_CXSMICON));

    iconData_ = {};
    iconData_.cbSize = sizeof(iconData_);
    iconData_.hWnd = hwnd_;
    iconData_.uID = kTrayIconId;
    iconData_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    iconData_.uCallbackMessage = kTrayCallbackMessage;
    iconData_.hIcon = icon_ != nullptr ? icon_ : LoadIcon(nullptr, IDI_INFORMATION);
    lstrcpynA(
        iconData_.szTip,
        "WebcamQRKeyboard - Ctrl+Alt+Q",
        sizeof(iconData_.szTip));

    if (!Shell_NotifyIconA(NIM_ADD, &iconData_)) {
        setLastErrorValue(lastError_);
        return false;
    }

    iconAdded_ = true;
    iconData_.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconA(NIM_SETVERSION, &iconData_);

    lastError_ = ERROR_SUCCESS;
    return true;
}

void TrayIcon::showNotification(
    const char* title,
    const char* message,
    NotificationLevel level) {
    if (!iconAdded_) {
        return;
    }

    iconData_.uFlags = NIF_INFO;
    iconData_.dwInfoFlags = notificationFlags(level);
    lstrcpynA(iconData_.szInfoTitle, title, sizeof(iconData_.szInfoTitle));
    lstrcpynA(iconData_.szInfo, message, sizeof(iconData_.szInfo));

    if (!Shell_NotifyIconA(NIM_MODIFY, &iconData_)) {
        setLastErrorValue(lastError_);
        return;
    }

    lastError_ = ERROR_SUCCESS;
}

void TrayIcon::setFloatingButtonVisible(bool visible) {
    floatingButtonVisible_ = visible;
}

void TrayIcon::setStartupEnabled(bool enabled) {
    startupEnabled_ = enabled;
}

void TrayIcon::setLanguage(Language language) {
    language_ = language;
}

void TrayIcon::setCameraIndex(int cameraIndex) {
    cameraIndex_ = cameraIndex;
}

void TrayIcon::setLocalization(const Localization* localization) {
    localization_ = localization;
}

void TrayIcon::remove() {
    if (!iconAdded_) {
        return;
    }

    Shell_NotifyIconA(NIM_DELETE, &iconData_);
    iconAdded_ = false;

    if (icon_ != nullptr) {
        DestroyIcon(icon_);
        icon_ = nullptr;
    }
}

HWND TrayIcon::hwnd() const {
    return hwnd_;
}

DWORD TrayIcon::lastError() const {
    return lastError_;
}

LRESULT CALLBACK TrayIcon::windowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    TrayIcon* trayIcon = nullptr;

    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<CREATESTRUCTA*>(lParam);
        trayIcon = static_cast<TrayIcon*>(createStruct->lpCreateParams);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(trayIcon));
    } else {
        trayIcon = reinterpret_cast<TrayIcon*>(
            GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    }

    if (trayIcon != nullptr) {
        return trayIcon->handleMessage(hwnd, message, wParam, lParam);
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

LRESULT TrayIcon::handleMessage(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    if (message == kTrayCallbackMessage) {
        const UINT event = LOWORD(lParam);

        if (event == WM_CONTEXTMENU || event == WM_RBUTTONUP) {
            showContextMenu();
            return 0;
        }

        if (event == NIN_SELECT ||
            event == NIN_KEYSELECT ||
            event == WM_LBUTTONDBLCLK) {
            requestScan();
            return 0;
        }
    }

    if (message == WM_DESTROY) {
        remove();
        return 0;
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

void TrayIcon::showContextMenu() {
    if (localization_ == nullptr) {
        return;
    }

    HMENU menu = CreatePopupMenu();
    if (menu == nullptr) {
        setLastErrorValue(lastError_);
        return;
    }

    const Localization& text = *localization_;
    AppendMenuA(menu, MF_STRING, kTrayCommandScan, text.text(TextId::MenuScanQr));
    AppendMenuA(
        menu,
        MF_STRING,
        kTrayCommandToggleFloatingButton,
        floatingButtonVisible_
            ? text.text(TextId::MenuHideFloatingButton)
            : text.text(TextId::MenuShowFloatingButton));
    AppendMenuA(
        menu,
        MF_STRING | (startupEnabled_ ? MF_CHECKED : MF_UNCHECKED),
        kTrayCommandToggleStartup,
        text.text(TextId::MenuStartWithWindows));
    HMENU cameraMenu = CreatePopupMenu();
    if (cameraMenu != nullptr) {
        AppendMenuA(
            cameraMenu,
            MF_STRING | (cameraIndex_ == kCameraAutoIndex ? MF_CHECKED : MF_UNCHECKED),
            kTrayCommandCameraAuto,
            text.text(TextId::MenuCameraAuto));
        AppendMenuA(cameraMenu, MF_SEPARATOR, 0, nullptr);

        for (int cameraIndex = kFirstCameraIndex;
             cameraIndex <= kLastCameraIndex;
             ++cameraIndex) {
            const std::string label = "Camera " + std::to_string(cameraIndex);
            AppendMenuA(
                cameraMenu,
                MF_STRING | (cameraIndex_ == cameraIndex ? MF_CHECKED : MF_UNCHECKED),
                kTrayCommandCameraBase + static_cast<UINT>(cameraIndex),
                label.c_str());
        }

        AppendMenuA(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(cameraMenu), text.text(TextId::MenuCamera));
    }
    HMENU languageMenu = CreatePopupMenu();
    if (languageMenu != nullptr) {
        AppendMenuA(
            languageMenu,
            MF_STRING | (language_ == Language::Spanish ? MF_CHECKED : MF_UNCHECKED),
            kTrayCommandLanguageSpanish,
            text.text(TextId::MenuLanguageSpanish));
        AppendMenuA(
            languageMenu,
            MF_STRING | (language_ == Language::English ? MF_CHECKED : MF_UNCHECKED),
            kTrayCommandLanguageEnglish,
            text.text(TextId::MenuLanguageEnglish));
        AppendMenuA(
            languageMenu,
            MF_STRING | (language_ == Language::German ? MF_CHECKED : MF_UNCHECKED),
            kTrayCommandLanguageGerman,
            text.text(TextId::MenuLanguageGerman));
        AppendMenuA(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(languageMenu), text.text(TextId::MenuLanguage));
    }
    AppendMenuA(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(menu, MF_STRING, kTrayCommandExit, text.text(TextId::MenuExit));

    POINT cursor{};
    GetCursorPos(&cursor);

    SetForegroundWindow(hwnd_);
    const UINT command = TrackPopupMenu(
        menu,
        TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        cursor.x,
        cursor.y,
        0,
        hwnd_,
        nullptr);

    DestroyMenu(menu);

    if (command != 0) {
        PostMessageA(hwnd_, WM_COMMAND, MAKEWPARAM(command, 0), 0);
    }

    PostMessageA(hwnd_, WM_NULL, 0, 0);
}

void TrayIcon::requestScan() {
    PostMessageA(hwnd_, WM_APP_TRAY_SCAN, 0, 0);
}

} // namespace webcam_qr
