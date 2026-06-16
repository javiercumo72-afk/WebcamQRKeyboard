#pragma once

#include "CameraScanner.h"
#include "CameraSelection.h"
#include "FloatingButton.h"
#include "KeyboardSender.h"
#include "Localization.h"
#include "StartupManager.h"
#include "TrayIcon.h"

#include <string>
#include <vector>

namespace webcam_qr {

class App {
public:
    int run();

private:
    struct InputTarget {
        HWND rootWindow = nullptr;
        HWND focusWindow = nullptr;
    };

    void requestScan(InputTarget target);
    void updateLastTargetWindow();
    bool isValidTargetWindow(HWND window) const;
    InputTarget captureForegroundTarget() const;
    const char* tr(TextId id) const;
    void setLanguage(Language language);
    void loadCameraSelection();
    void saveCameraSelection() const;
    void setCameraIndex(int cameraIndex);
    std::string cameraSelectionText() const;
    std::vector<int> scanCandidateCameraIndices() const;

    FloatingButton floatingButton_;
    KeyboardSender keyboardSender_;
    Localization localization_;
    StartupManager startupManager_;
    TrayIcon trayIcon_;
    InputTarget lastTarget_;
    int cameraIndex_ = kCameraAutoIndex;
};

} // namespace webcam_qr
