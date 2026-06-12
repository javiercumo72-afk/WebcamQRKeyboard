#pragma once

#include <windows.h>

#include <string>

namespace webcam_qr {

class KeyboardSender {
public:
    bool sendTextAndEnterToWindow(
        const std::string& utf8Text,
        HWND targetWindow,
        HWND focusWindow = nullptr);

    DWORD lastError() const;

private:
    static std::wstring utf8ToWide(const std::string& utf8Text);
    bool activateTargetWindow(HWND targetWindow, HWND focusWindow);
    bool sendTextAndEnter(const std::wstring& text);

    DWORD lastError_ = 0;
};

} // namespace webcam_qr
