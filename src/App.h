#pragma once

#include "CameraScanner.h"
#include "FloatingButton.h"
#include "KeyboardSender.h"
#include "Localization.h"
#include "StartupManager.h"
#include "TrayIcon.h"

namespace webcam_qr {

class App {
public:
    int run();

private:
    struct InputTarget {
        HWND rootWindow = nullptr;
        HWND focusWindow = nullptr;
    };

    static constexpr int kCameraIndex = 0;

    void requestScan(InputTarget target);
    void updateLastTargetWindow();
    bool isValidTargetWindow(HWND window) const;
    InputTarget captureForegroundTarget() const;
    const char* tr(TextId id) const;
    void setLanguage(Language language);

    CameraScanner cameraScanner_{kCameraIndex};
    FloatingButton floatingButton_;
    KeyboardSender keyboardSender_;
    Localization localization_;
    StartupManager startupManager_;
    TrayIcon trayIcon_;
    InputTarget lastTarget_;
};

} // namespace webcam_qr
