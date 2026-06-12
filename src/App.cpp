#include "App.h"

#include "AppMessages.h"
#include "HotkeyManager.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

namespace webcam_qr {

namespace {

constexpr int kScanHotkeyId = 1;
constexpr UINT kScanHotkeyModifiers = MOD_CONTROL | MOD_ALT | MOD_NOREPEAT;
constexpr UINT kScanHotkeyKey = 'Q';
constexpr UINT_PTR kTargetWindowTimerId = 10;
constexpr UINT kTargetWindowTimerMs = 100;

std::string getWindowClassName(HWND window) {
    char className[256]{};
    GetClassNameA(window, className, static_cast<int>(sizeof(className)));
    return className;
}

std::string toLower(std::string value) {
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
    return value;
}

bool endsWith(std::string value, std::string suffix) {
    value = toLower(value);
    suffix = toLower(suffix);

    return value.size() >= suffix.size() &&
        value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string getWindowProcessImageName(HWND window) {
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    if (processId == 0) {
        return {};
    }

    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (process == nullptr) {
        return {};
    }

    char imageName[MAX_PATH]{};
    DWORD imageNameSize = static_cast<DWORD>(sizeof(imageName));
    const BOOL ok = QueryFullProcessImageNameA(process, 0, imageName, &imageNameSize);
    CloseHandle(process);

    if (!ok) {
        return {};
    }

    return imageName;
}

bool isWindowInsideRoot(HWND rootWindow, HWND childWindow) {
    return childWindow != nullptr &&
        (childWindow == rootWindow || IsChild(rootWindow, childWindow));
}

void showStartupError(const char* message) {
    MessageBoxA(
        nullptr,
        message,
        "WebcamQRKeyboard",
        MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
}

} // namespace

void App::requestScan(InputTarget target) {
    if (!isValidTargetWindow(target.rootWindow)) {
        std::cerr << "No valid target window is available for this scan. ";
        std::cerr << "Activate Excel, Word, Notepad, or another target field first.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::ActivateTarget),
            NotificationLevel::Warning);
        return;
    }

    target.rootWindow = GetAncestor(target.rootWindow, GA_ROOT);
    if (!isWindowInsideRoot(target.rootWindow, target.focusWindow)) {
        target.focusWindow = nullptr;
    }
    lastTarget_ = target;

    std::cout << "Scan requested. Opening webcam 0...\n";

    const auto scanResult = cameraScanner_.scanOnce();
    if (scanResult.status == CameraScanner::ScanStatus::CameraOpenFailed) {
        std::cerr << "Camera could not be opened.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::CameraOpenFailed),
            NotificationLevel::Error);
        return;
    }

    if (scanResult.status == CameraScanner::ScanStatus::FrameReadFailed) {
        std::cerr << "Camera frame could not be read.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::FrameReadFailed),
            NotificationLevel::Error);
        return;
    }

    if (scanResult.status == CameraScanner::ScanStatus::Cancelled) {
        std::cout << "Scan cancelled.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::ScanCancelled),
            NotificationLevel::Warning);
        std::cout << "Standby. Press Ctrl+Alt+Q or use the tray icon to scan again.\n";
        return;
    }

    std::cout << "QR detected: " << scanResult.text << '\n';

    if (!isValidTargetWindow(target.rootWindow)) {
        std::cerr << "Target window is no longer valid after scanning.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::TargetChanged),
            NotificationLevel::Warning);
        return;
    }

    if (keyboardSender_.sendTextAndEnterToWindow(
            scanResult.text, target.rootWindow, target.focusWindow)) {
        std::cout << "QR text sent to target window.\n";
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::QrSent),
            NotificationLevel::Info);
    } else {
        std::cerr << "Could not send QR text. Windows error: "
                  << keyboardSender_.lastError() << '\n';
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::SendFailed),
            NotificationLevel::Error);
    }

    std::cout << "Standby. Press Ctrl+Alt+Q or use the tray icon to scan again.\n";
}

void App::updateLastTargetWindow() {
    InputTarget target = captureForegroundTarget();
    if (!isValidTargetWindow(target.rootWindow)) {
        return;
    }

    lastTarget_ = target;
}

bool App::isValidTargetWindow(HWND window) const {
    if (window == nullptr || !IsWindow(window) || !IsWindowVisible(window)) {
        return false;
    }

    HWND rootWindow = GetAncestor(window, GA_ROOT);
    if (rootWindow == nullptr) {
        return false;
    }

    if (rootWindow == trayIcon_.hwnd() ||
        rootWindow == floatingButton_.hwnd() ||
        rootWindow == GetConsoleWindow()) {
        return false;
    }

    DWORD processId = 0;
    GetWindowThreadProcessId(rootWindow, &processId);
    if (processId == GetCurrentProcessId()) {
        return false;
    }

    const std::string className = getWindowClassName(rootWindow);
    if (className == "Shell_TrayWnd" ||
        className == "Shell_SecondaryTrayWnd" ||
        className == "NotifyIconOverflowWindow" ||
        className == "NotifyIconOverflowWindowClass" ||
        className == "Windows.UI.Core.CoreWindow" ||
        className == "Xaml_WindowedPopupClass" ||
        className == "TaskListThumbnailWnd" ||
        className == "DV2ControlHost" ||
        className == "SysShadow" ||
        className == "Progman" ||
        className == "WorkerW" ||
        className == "ConsoleWindowClass" ||
        className == "CASCADIA_HOSTING_WINDOW_CLASS") {
        return false;
    }

    const std::string processImage = getWindowProcessImageName(rootWindow);
    if (endsWith(processImage, "\\explorer.exe")) {
        return false;
    }

    return true;
}

App::InputTarget App::captureForegroundTarget() const {
    HWND foregroundWindow = GetForegroundWindow();
    if (!isValidTargetWindow(foregroundWindow)) {
        return {};
    }

    InputTarget target{};
    target.rootWindow = GetAncestor(foregroundWindow, GA_ROOT);

    DWORD foregroundProcessId = 0;
    const DWORD foregroundThreadId =
        GetWindowThreadProcessId(foregroundWindow, &foregroundProcessId);

    GUITHREADINFO guiThreadInfo{};
    guiThreadInfo.cbSize = sizeof(guiThreadInfo);

    if (GetGUIThreadInfo(foregroundThreadId, &guiThreadInfo)) {
        HWND focusedWindow = guiThreadInfo.hwndFocus != nullptr
            ? guiThreadInfo.hwndFocus
            : guiThreadInfo.hwndCaret;

        if (isWindowInsideRoot(target.rootWindow, focusedWindow)) {
            target.focusWindow = focusedWindow;
        }
    }

    return target;
}

const char* App::tr(TextId id) const {
    return localization_.text(id);
}

void App::setLanguage(Language language) {
    localization_.setLanguage(language);
    localization_.save();
    trayIcon_.setLanguage(language);
    trayIcon_.showNotification(
        "WebcamQRKeyboard",
        tr(TextId::LanguageChanged),
        NotificationLevel::Info);
}

int App::run() {
    std::cout << "WebcamQRKeyboard started.\n";
    localization_.load();

    const HINSTANCE instance = GetModuleHandle(nullptr);
    if (!trayIcon_.create(instance)) {
        std::cerr << "Could not create tray icon. Windows error: "
                  << trayIcon_.lastError() << '\n';
        showStartupError(tr(TextId::TrayCreateFailed));
        return 1;
    }
    trayIcon_.setLocalization(&localization_);
    trayIcon_.setLanguage(localization_.language());

    std::cout << "Tray icon created. Check the notification area near the clock";
    std::cout << " or the hidden icons menu (^).\n";
    trayIcon_.showNotification(
        "WebcamQRKeyboard",
        tr(TextId::AppReady));

    if (!floatingButton_.create(instance, trayIcon_.hwnd(), kTrayCommandScan)) {
        std::cerr << "Could not create floating QR button. Windows error: "
                  << floatingButton_.lastError() << '\n';
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::FloatingButtonCreateFailed),
            NotificationLevel::Warning);
    } else {
        std::cout << "Floating QR button created near the bottom-right of the screen.\n";
        trayIcon_.setFloatingButtonVisible(floatingButton_.isVisible());
    }
    trayIcon_.setStartupEnabled(startupManager_.isEnabled());

    HotkeyManager scanHotkey;
    if (!scanHotkey.registerHotkey(
            kScanHotkeyId, kScanHotkeyModifiers, kScanHotkeyKey)) {
        std::cerr << "Could not register Ctrl+Alt+Q. Windows error: "
                  << scanHotkey.lastError() << '\n';
        trayIcon_.showNotification(
            "WebcamQRKeyboard",
            tr(TextId::HotkeyInUse),
            NotificationLevel::Error);
        showStartupError(tr(TextId::HotkeyInUse));
        return 1;
    }

    std::cout << "Standby. Press Ctrl+Alt+Q to scan one QR code.\n";
    std::cout << "You can also use the WebcamQRKeyboard tray icon.\n";
    std::cout << "During scanning, press ESC or close the video window to cancel.\n";
    std::cout << "Use the tray icon menu, close this console window, or press Ctrl+C to exit.\n";

    SetTimer(trayIcon_.hwnd(), kTargetWindowTimerId, kTargetWindowTimerMs, nullptr);
    updateLastTargetWindow();

    MSG message{};
    while (true) {
        const BOOL result = GetMessage(&message, nullptr, 0, 0);
        if (result == -1) {
            std::cerr << "GetMessage failed. Windows error: " << GetLastError() << '\n';
            return 1;
        }

        if (result == 0) {
            break;
        }

        if (message.message == singleInstanceMessage()) {
            trayIcon_.showNotification(
                "WebcamQRKeyboard",
                tr(TextId::AlreadyRunning));
            if (floatingButton_.isVisible()) {
                SetWindowPos(
                    floatingButton_.hwnd(),
                    HWND_TOPMOST,
                    0,
                    0,
                    0,
                    0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
            continue;
        }

        if (message.message == WM_TIMER &&
            message.wParam == kTargetWindowTimerId) {
            updateLastTargetWindow();
            continue;
        }

        if (message.message == WM_HOTKEY &&
            static_cast<int>(message.wParam) == kScanHotkeyId) {
            InputTarget target = captureForegroundTarget();
            if (isValidTargetWindow(target.rootWindow)) {
                lastTarget_ = target;
            }
            requestScan(lastTarget_);
            continue;
        }

        if (message.message == WM_COMMAND) {
            switch (LOWORD(message.wParam)) {
            case kTrayCommandScan:
                requestScan(lastTarget_);
                continue;
            case kTrayCommandToggleFloatingButton:
                floatingButton_.toggleVisible();
                trayIcon_.setFloatingButtonVisible(floatingButton_.isVisible());
                trayIcon_.showNotification(
                    "WebcamQRKeyboard",
                    floatingButton_.isVisible()
                        ? tr(TextId::FloatingButtonShown)
                        : tr(TextId::FloatingButtonHidden),
                    NotificationLevel::Info);
                continue;
            case kTrayCommandToggleStartup: {
                const bool enableStartup = !startupManager_.isEnabled();
                if (startupManager_.setEnabled(enableStartup)) {
                    trayIcon_.setStartupEnabled(enableStartup);
                    trayIcon_.showNotification(
                        "WebcamQRKeyboard",
                        enableStartup
                            ? tr(TextId::StartWithWindowsEnabled)
                            : tr(TextId::StartWithWindowsDisabled),
                        NotificationLevel::Info);
                } else {
                    trayIcon_.setStartupEnabled(startupManager_.isEnabled());
                    trayIcon_.showNotification(
                        "WebcamQRKeyboard",
                        tr(TextId::StartupChangedFailed),
                        NotificationLevel::Error);
                }
                continue;
            }
            case kTrayCommandLanguageSpanish:
                setLanguage(Language::Spanish);
                continue;
            case kTrayCommandLanguageEnglish:
                setLanguage(Language::English);
                continue;
            case kTrayCommandLanguageGerman:
                setLanguage(Language::German);
                continue;
            case kTrayCommandExit:
                PostQuitMessage(0);
                continue;
            default:
                break;
            }
        }

        if (message.message == WM_APP_TRAY_SCAN) {
            requestScan(lastTarget_);
            continue;
        }

        TranslateMessage(&message);
        DispatchMessage(&message);
    }

    KillTimer(trayIcon_.hwnd(), kTargetWindowTimerId);

    return 0;
}

} // namespace webcam_qr
