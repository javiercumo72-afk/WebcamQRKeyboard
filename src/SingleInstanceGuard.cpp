#include "SingleInstanceGuard.h"

#include "AppMessages.h"

namespace webcam_qr {

SingleInstanceGuard::SingleInstanceGuard() {
    mutex_ = CreateMutexA(nullptr, TRUE, kSingleInstanceMutexName);
    if (mutex_ == nullptr) {
        lastError_ = GetLastError();
        return;
    }

    lastError_ = GetLastError();
    primary_ = lastError_ != ERROR_ALREADY_EXISTS;
}

SingleInstanceGuard::~SingleInstanceGuard() {
    if (mutex_ == nullptr) {
        return;
    }

    if (primary_) {
        ReleaseMutex(mutex_);
    }

    CloseHandle(mutex_);
    mutex_ = nullptr;
}

bool SingleInstanceGuard::isPrimary() const {
    return primary_;
}

void SingleInstanceGuard::notifyExistingInstance() const {
    const UINT message = singleInstanceMessage();
    if (message == 0) {
        return;
    }

    PostMessageA(HWND_BROADCAST, message, 0, 0);
}

DWORD SingleInstanceGuard::lastError() const {
    return lastError_;
}

} // namespace webcam_qr
