#include "Localization.h"

#include "Settings.h"

#include <windows.h>

namespace webcam_qr {

namespace {

constexpr char kSettingsSection[] = "General";
constexpr char kLanguageKey[] = "Language";

const char* languageCode(Language language) {
    switch (language) {
    case Language::English:
        return "en";
    case Language::German:
        return "de";
    case Language::Spanish:
    default:
        return "es";
    }
}

Language languageFromCode(const char* code) {
    if (lstrcmpiA(code, "en") == 0) {
        return Language::English;
    }

    if (lstrcmpiA(code, "de") == 0) {
        return Language::German;
    }

    return Language::Spanish;
}

const char* spanishText(TextId id) {
    switch (id) {
    case TextId::AppReady:
        return "Listo. Usa Ctrl+Alt+Q, el icono pequeno o el boton QR.";
    case TextId::AlreadyRunning:
        return "Ya esta en ejecucion. Usa Ctrl+Alt+Q, el icono pequeno o el boton QR.";
    case TextId::ActivateTarget:
        return "Activa primero Excel, Word, Notepad u otro campo destino.";
    case TextId::CameraOpenFailed:
        return "No se pudo abrir la camara. Revisa si otra app la esta usando.";
    case TextId::FrameReadFailed:
        return "La camara se abrio, pero no envio imagen. Intenta de nuevo.";
    case TextId::ScanCancelled:
        return "Escaneo cancelado. No se envio texto.";
    case TextId::TargetChanged:
        return "La ventana destino cambio o se cerro. Activala e intenta de nuevo.";
    case TextId::QrSent:
        return "QR enviado correctamente.";
    case TextId::SendFailed:
        return "No se pudo escribir el QR. Activa el campo destino e intenta otra vez.";
    case TextId::TrayCreateFailed:
        return "No se pudo crear el icono de la bandeja de Windows.";
    case TextId::FloatingButtonCreateFailed:
        return "No se pudo crear el boton flotante. Usa Ctrl+Alt+Q o el icono pequeno.";
    case TextId::HotkeyInUse:
        return "Ctrl+Alt+Q ya esta en uso por otra app.";
    case TextId::StartupChangedFailed:
        return "No se pudo cambiar el inicio con Windows.";
    case TextId::FloatingButtonShown:
        return "Boton QR flotante visible.";
    case TextId::FloatingButtonHidden:
        return "Boton QR flotante oculto.";
    case TextId::StartWithWindowsEnabled:
        return "Se iniciara con Windows.";
    case TextId::StartWithWindowsDisabled:
        return "No se iniciara con Windows.";
    case TextId::MenuScanQr:
        return "Escanear QR";
    case TextId::MenuHideFloatingButton:
        return "Ocultar boton flotante";
    case TextId::MenuShowFloatingButton:
        return "Mostrar boton flotante";
    case TextId::MenuStartWithWindows:
        return "Iniciar con Windows";
    case TextId::MenuLanguage:
        return "Idioma";
    case TextId::MenuLanguageSpanish:
        return "Espanol";
    case TextId::MenuLanguageEnglish:
        return "English";
    case TextId::MenuLanguageGerman:
        return "Deutsch";
    case TextId::MenuCamera:
        return "Camara";
    case TextId::MenuCameraAuto:
        return "Auto";
    case TextId::CameraChanged:
        return "Camara seleccionada:";
    case TextId::MenuExit:
        return "Salir";
    case TextId::LanguageChanged:
        return "Idioma cambiado.";
    default:
        return "";
    }
}

const char* englishText(TextId id) {
    switch (id) {
    case TextId::AppReady:
        return "Ready. Use Ctrl+Alt+Q, the tray icon, or the QR button.";
    case TextId::AlreadyRunning:
        return "Already running. Use Ctrl+Alt+Q, the tray icon, or the QR button.";
    case TextId::ActivateTarget:
        return "Activate Excel, Word, Notepad, or another target field first.";
    case TextId::CameraOpenFailed:
        return "Could not open the camera. Check if another app is using it.";
    case TextId::FrameReadFailed:
        return "The camera opened, but did not provide an image. Try again.";
    case TextId::ScanCancelled:
        return "Scan cancelled. No text was sent.";
    case TextId::TargetChanged:
        return "The target window changed or closed. Activate it and try again.";
    case TextId::QrSent:
        return "QR text sent successfully.";
    case TextId::SendFailed:
        return "Could not type the QR text. Activate the target field and try again.";
    case TextId::TrayCreateFailed:
        return "Could not create the Windows tray icon.";
    case TextId::FloatingButtonCreateFailed:
        return "Could not create the floating button. Use Ctrl+Alt+Q or the tray icon.";
    case TextId::HotkeyInUse:
        return "Ctrl+Alt+Q is already used by another app.";
    case TextId::StartupChangedFailed:
        return "Could not change the Windows startup setting.";
    case TextId::FloatingButtonShown:
        return "Floating QR button shown.";
    case TextId::FloatingButtonHidden:
        return "Floating QR button hidden.";
    case TextId::StartWithWindowsEnabled:
        return "Will start with Windows.";
    case TextId::StartWithWindowsDisabled:
        return "Will not start with Windows.";
    case TextId::MenuScanQr:
        return "Scan QR";
    case TextId::MenuHideFloatingButton:
        return "Hide Floating Button";
    case TextId::MenuShowFloatingButton:
        return "Show Floating Button";
    case TextId::MenuStartWithWindows:
        return "Start with Windows";
    case TextId::MenuLanguage:
        return "Language";
    case TextId::MenuLanguageSpanish:
        return "Espanol";
    case TextId::MenuLanguageEnglish:
        return "English";
    case TextId::MenuLanguageGerman:
        return "Deutsch";
    case TextId::MenuCamera:
        return "Camera";
    case TextId::MenuCameraAuto:
        return "Auto";
    case TextId::CameraChanged:
        return "Selected camera:";
    case TextId::MenuExit:
        return "Exit";
    case TextId::LanguageChanged:
        return "Language changed.";
    default:
        return "";
    }
}

const char* germanText(TextId id) {
    switch (id) {
    case TextId::AppReady:
        return "Bereit. Nutze Strg+Alt+Q, das Tray-Symbol oder die QR-Schaltflaeche.";
    case TextId::AlreadyRunning:
        return "Laeuft bereits. Nutze Strg+Alt+Q, das Tray-Symbol oder die QR-Schaltflaeche.";
    case TextId::ActivateTarget:
        return "Aktiviere zuerst Excel, Word, Notepad oder ein anderes Zielfeld.";
    case TextId::CameraOpenFailed:
        return "Die Kamera konnte nicht geoeffnet werden. Pruefe, ob eine andere App sie nutzt.";
    case TextId::FrameReadFailed:
        return "Die Kamera wurde geoeffnet, liefert aber kein Bild. Bitte erneut versuchen.";
    case TextId::ScanCancelled:
        return "Scan abgebrochen. Es wurde kein Text gesendet.";
    case TextId::TargetChanged:
        return "Das Zielfenster wurde geaendert oder geschlossen. Aktiviere es erneut.";
    case TextId::QrSent:
        return "QR-Text erfolgreich gesendet.";
    case TextId::SendFailed:
        return "QR-Text konnte nicht geschrieben werden. Zielfeld aktivieren und erneut versuchen.";
    case TextId::TrayCreateFailed:
        return "Das Windows-Tray-Symbol konnte nicht erstellt werden.";
    case TextId::FloatingButtonCreateFailed:
        return "Die schwebende Schaltflaeche konnte nicht erstellt werden. Nutze Strg+Alt+Q oder das Tray-Symbol.";
    case TextId::HotkeyInUse:
        return "Strg+Alt+Q wird bereits von einer anderen App verwendet.";
    case TextId::StartupChangedFailed:
        return "Die Windows-Startoption konnte nicht geaendert werden.";
    case TextId::FloatingButtonShown:
        return "Schwebende QR-Schaltflaeche eingeblendet.";
    case TextId::FloatingButtonHidden:
        return "Schwebende QR-Schaltflaeche ausgeblendet.";
    case TextId::StartWithWindowsEnabled:
        return "Startet mit Windows.";
    case TextId::StartWithWindowsDisabled:
        return "Startet nicht mit Windows.";
    case TextId::MenuScanQr:
        return "QR scannen";
    case TextId::MenuHideFloatingButton:
        return "Schwebende Schaltflaeche ausblenden";
    case TextId::MenuShowFloatingButton:
        return "Schwebende Schaltflaeche anzeigen";
    case TextId::MenuStartWithWindows:
        return "Mit Windows starten";
    case TextId::MenuLanguage:
        return "Sprache";
    case TextId::MenuLanguageSpanish:
        return "Espanol";
    case TextId::MenuLanguageEnglish:
        return "English";
    case TextId::MenuLanguageGerman:
        return "Deutsch";
    case TextId::MenuCamera:
        return "Kamera";
    case TextId::MenuCameraAuto:
        return "Auto";
    case TextId::CameraChanged:
        return "Ausgewaehlte Kamera:";
    case TextId::MenuExit:
        return "Beenden";
    case TextId::LanguageChanged:
        return "Sprache geaendert.";
    default:
        return "";
    }
}

} // namespace

void Localization::load() {
    const std::string path = settingsPath();
    if (path.empty()) {
        return;
    }

    char code[16]{};
    GetPrivateProfileStringA(
        kSettingsSection,
        kLanguageKey,
        languageCode(language_),
        code,
        static_cast<DWORD>(sizeof(code)),
        path.c_str());

    language_ = languageFromCode(code);
}

void Localization::save() const {
    const std::string path = settingsPath();
    if (path.empty()) {
        return;
    }

    WritePrivateProfileStringA(
        kSettingsSection,
        kLanguageKey,
        languageCode(language_),
        path.c_str());
}

Language Localization::language() const {
    return language_;
}

void Localization::setLanguage(Language language) {
    language_ = language;
}

const char* Localization::text(TextId id) const {
    switch (language_) {
    case Language::English:
        return englishText(id);
    case Language::German:
        return germanText(id);
    case Language::Spanish:
    default:
        return spanishText(id);
    }
}

} // namespace webcam_qr
