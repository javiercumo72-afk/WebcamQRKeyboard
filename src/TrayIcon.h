#pragma once

#include "CameraSelection.h"
#include "Localization.h"

#include <windows.h>

namespace webcam_qr {

enum class NotificationLevel {
    Info,
    Warning,
    Error
};

constexpr UINT kTrayCommandScan = 1001;
constexpr UINT kTrayCommandExit = 1002;
constexpr UINT kTrayCommandToggleFloatingButton = 1003;
constexpr UINT kTrayCommandToggleStartup = 1004;
constexpr UINT kTrayCommandLanguageSpanish = 1005;
constexpr UINT kTrayCommandLanguageEnglish = 1006;
constexpr UINT kTrayCommandLanguageGerman = 1007;
constexpr UINT kTrayCommandCameraAuto = 1008;
constexpr UINT kTrayCommandCameraBase = 1100;
constexpr UINT kTrayCommandCameraLast = kTrayCommandCameraBase + kLastCameraIndex;
constexpr UINT kTrayCallbackMessage = WM_APP + 1;
constexpr UINT WM_APP_TRAY_SCAN = WM_APP + 2;

class TrayIcon {
public:
    TrayIcon() = default;
    ~TrayIcon();

    TrayIcon(const TrayIcon&) = delete;
    TrayIcon& operator=(const TrayIcon&) = delete;

    bool create(HINSTANCE instance);
    void remove();
    void showNotification(
        const char* title,
        const char* message,
        NotificationLevel level = NotificationLevel::Info);
    void setFloatingButtonVisible(bool visible);
    void setStartupEnabled(bool enabled);
    void setLanguage(Language language);
    void setCameraIndex(int cameraIndex);
    void setLocalization(const Localization* localization);

    HWND hwnd() const;
    DWORD lastError() const;

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    LRESULT handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    bool createHiddenWindow(HINSTANCE instance);
    bool addIcon();
    void showContextMenu();
    void requestScan();

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    HICON icon_ = nullptr;
    NOTIFYICONDATAA iconData_{};
    bool iconAdded_ = false;
    bool floatingButtonVisible_ = true;
    bool startupEnabled_ = false;
    int cameraIndex_ = kCameraAutoIndex;
    Language language_ = Language::Spanish;
    const Localization* localization_ = nullptr;
    DWORD lastError_ = ERROR_SUCCESS;
};

} // namespace webcam_qr
