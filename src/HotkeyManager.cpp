#include "HotkeyManager.h"

namespace webcam_qr {

HotkeyManager::~HotkeyManager() {
    unregister();
}

bool HotkeyManager::registerHotkey(int id, UINT modifiers, UINT key) {
    unregister();

    if (RegisterHotKey(nullptr, id, modifiers, key)) {
        registered_ = true;
        id_ = id;
        lastError_ = 0;
        return true;
    }

    lastError_ = GetLastError();
    id_ = 0;
    return false;
}

void HotkeyManager::unregister() {
    if (!registered_) {
        return;
    }

    UnregisterHotKey(nullptr, id_);
    registered_ = false;
    id_ = 0;
}

DWORD HotkeyManager::lastError() const {
    return lastError_;
}

} // namespace webcam_qr
