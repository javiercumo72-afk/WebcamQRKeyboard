#pragma once

#include <windows.h>

namespace webcam_qr {

class SingleInstanceGuard {
public:
    SingleInstanceGuard();
    ~SingleInstanceGuard();

    SingleInstanceGuard(const SingleInstanceGuard&) = delete;
    SingleInstanceGuard& operator=(const SingleInstanceGuard&) = delete;

    bool isPrimary() const;
    void notifyExistingInstance() const;
    DWORD lastError() const;

private:
    HANDLE mutex_ = nullptr;
    bool primary_ = false;
    DWORD lastError_ = ERROR_SUCCESS;
};

} // namespace webcam_qr
