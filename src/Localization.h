#pragma once

namespace webcam_qr {

enum class Language {
    Spanish,
    English,
    German
};

enum class TextId {
    AppReady,
    AlreadyRunning,
    ActivateTarget,
    CameraOpenFailed,
    FrameReadFailed,
    ScanCancelled,
    TargetChanged,
    QrSent,
    SendFailed,
    TrayCreateFailed,
    FloatingButtonCreateFailed,
    HotkeyInUse,
    StartupChangedFailed,
    FloatingButtonShown,
    FloatingButtonHidden,
    StartWithWindowsEnabled,
    StartWithWindowsDisabled,
    MenuScanQr,
    MenuHideFloatingButton,
    MenuShowFloatingButton,
    MenuStartWithWindows,
    MenuLanguage,
    MenuLanguageSpanish,
    MenuLanguageEnglish,
    MenuLanguageGerman,
    MenuCamera,
    MenuCameraAuto,
    CameraChanged,
    MenuExit,
    LanguageChanged
};

class Localization {
public:
    void load();
    void save() const;

    Language language() const;
    void setLanguage(Language language);

    const char* text(TextId id) const;

private:
    Language language_ = Language::Spanish;
};

} // namespace webcam_qr
