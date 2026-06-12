#include "App.h"
#include "SingleInstanceGuard.h"

namespace {

int runApp() {
    webcam_qr::SingleInstanceGuard singleInstanceGuard;
    if (!singleInstanceGuard.isPrimary()) {
        singleInstanceGuard.notifyExistingInstance();
        return 0;
    }

    webcam_qr::App app;
    return app.run();
}

} // namespace

int main() {
    return runApp();
}

#ifdef _WIN32
#include <windows.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return runApp();
}
#endif
