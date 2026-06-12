#include "Settings.h"

#include <windows.h>

namespace webcam_qr {

std::string appDataDirectory() {
    DWORD requiredSize = GetEnvironmentVariableA("APPDATA", nullptr, 0);
    if (requiredSize == 0) {
        return {};
    }

    std::string directory(requiredSize, '\0');
    const DWORD written = GetEnvironmentVariableA(
        "APPDATA",
        directory.data(),
        requiredSize);

    if (written == 0 || written >= requiredSize) {
        return {};
    }

    directory.resize(written);
    return directory + "\\WebcamQRKeyboard";
}

std::string settingsPath() {
    const std::string directory = appDataDirectory();
    if (directory.empty()) {
        return {};
    }

    CreateDirectoryA(directory.c_str(), nullptr);
    return directory + "\\settings.ini";
}

} // namespace webcam_qr
