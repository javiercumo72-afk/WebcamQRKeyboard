#pragma once

#include <windows.h>

namespace webcam_qr {

class HotkeyManager {
public:
    HotkeyManager() = default;
    ~HotkeyManager();

    HotkeyManager(const HotkeyManager&) = delete;
    HotkeyManager& operator=(const HotkeyManager&) = delete;

    bool registerHotkey(int id, UINT modifiers, UINT key);
    void unregister();

    DWORD lastError() const;

private:
    bool registered_ = false;
    int id_ = 0;
    DWORD lastError_ = 0;
};

} // namespace webcam_qr
