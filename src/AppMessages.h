#pragma once

#include <windows.h>

namespace webcam_qr {

constexpr char kSingleInstanceMutexName[] = "Local\\WebcamQRKeyboard.SingleInstance";
constexpr char kSingleInstanceMessageName[] = "WebcamQRKeyboard.SingleInstance.Activate";

inline UINT singleInstanceMessage() {
    return RegisterWindowMessageA(kSingleInstanceMessageName);
}

} // namespace webcam_qr
