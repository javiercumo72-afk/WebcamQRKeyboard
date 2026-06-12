#pragma once

#include <windows.h>

namespace webcam_qr {

class StartupManager {
public:
    bool isEnabled() const;
    bool setEnabled(bool enabled);

    DWORD lastError() const;

private:
    static constexpr const char* kRunValueName = "WebcamQRKeyboard";

    bool currentExecutablePath(char* buffer, DWORD bufferSize) const;
    bool openRunKey(REGSAM access, HKEY& key) const;
    bool readRunValue(char* buffer, DWORD bufferSize, DWORD& valueType) const;

    mutable DWORD lastError_ = ERROR_SUCCESS;
};

} // namespace webcam_qr
