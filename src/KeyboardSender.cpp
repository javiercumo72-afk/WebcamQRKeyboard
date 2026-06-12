#include "KeyboardSender.h"

#include <vector>

namespace webcam_qr {

namespace {

HWND rootWindow(HWND window) {
    if (window == nullptr) {
        return nullptr;
    }

    HWND root = GetAncestor(window, GA_ROOT);
    return root != nullptr ? root : window;
}

class ScopedThreadInputAttach {
public:
    ScopedThreadInputAttach(DWORD currentThread, DWORD otherThread)
        : currentThread_(currentThread),
          otherThread_(otherThread) {
        if (otherThread_ != 0 && otherThread_ != currentThread_) {
            attached_ = AttachThreadInput(currentThread_, otherThread_, TRUE) != FALSE;
        }
    }

    ~ScopedThreadInputAttach() {
        if (attached_) {
            AttachThreadInput(currentThread_, otherThread_, FALSE);
        }
    }

    ScopedThreadInputAttach(const ScopedThreadInputAttach&) = delete;
    ScopedThreadInputAttach& operator=(const ScopedThreadInputAttach&) = delete;

private:
    DWORD currentThread_ = 0;
    DWORD otherThread_ = 0;
    bool attached_ = false;
};

bool sameRootWindow(HWND first, HWND second) {
    return rootWindow(first) == rootWindow(second);
}

bool isWindowInsideRoot(HWND root, HWND child) {
    return child != nullptr && (child == root || IsChild(root, child));
}

void tapAltKeyToUnlockForeground() {
    INPUT inputs[2]{};

    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_MENU;

    inputs[1] = inputs[0];
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(2, inputs, sizeof(INPUT));
}

} // namespace

std::wstring KeyboardSender::utf8ToWide(const std::string& utf8Text) {
    if (utf8Text.empty()) {
        return {};
    }

    const int requiredSize = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        utf8Text.data(),
        static_cast<int>(utf8Text.size()),
        nullptr,
        0);

    if (requiredSize <= 0) {
        return {};
    }

    std::wstring wideText(static_cast<std::size_t>(requiredSize), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        utf8Text.data(),
        static_cast<int>(utf8Text.size()),
        wideText.data(),
        requiredSize);

    return wideText;
}

bool KeyboardSender::activateTargetWindow(HWND targetWindow, HWND focusWindow) {
    targetWindow = rootWindow(targetWindow);
    if (targetWindow == nullptr || !IsWindow(targetWindow)) {
        lastError_ = ERROR_INVALID_WINDOW_HANDLE;
        return false;
    }

    if (IsIconic(targetWindow)) {
        ShowWindow(targetWindow, SW_RESTORE);
    }

    if (!isWindowInsideRoot(targetWindow, focusWindow)) {
        focusWindow = nullptr;
    }

    DWORD targetProcessId = 0;
    const DWORD targetThreadId = GetWindowThreadProcessId(
        focusWindow != nullptr ? focusWindow : targetWindow,
        &targetProcessId);
    const DWORD currentThreadId = GetCurrentThreadId();

    HWND foregroundWindow = GetForegroundWindow();
    DWORD foregroundProcessId = 0;
    const DWORD foregroundThreadId = foregroundWindow != nullptr
        ? GetWindowThreadProcessId(foregroundWindow, &foregroundProcessId)
        : 0;

    ScopedThreadInputAttach attachTarget(currentThreadId, targetThreadId);
    ScopedThreadInputAttach attachForeground(currentThreadId, foregroundThreadId);

    for (int attempt = 0; attempt < 5; ++attempt) {
        if (attempt == 2) {
            tapAltKeyToUnlockForeground();
        }

        if (IsIconic(targetWindow)) {
            ShowWindow(targetWindow, SW_RESTORE);
        } else {
            ShowWindow(targetWindow, SW_SHOW);
        }

        BringWindowToTop(targetWindow);
        SetForegroundWindow(targetWindow);
        SetActiveWindow(targetWindow);

        if (focusWindow != nullptr && IsWindow(focusWindow)) {
            SetFocus(focusWindow);
        }

        Sleep(100);

        if (sameRootWindow(GetForegroundWindow(), targetWindow)) {
            lastError_ = ERROR_SUCCESS;
            return true;
        }
    }

    lastError_ = GetLastError();
    if (lastError_ == ERROR_SUCCESS) {
        lastError_ = ERROR_ACCESS_DENIED;
    }
    return false;
}

bool KeyboardSender::sendTextAndEnter(const std::wstring& text) {
    std::vector<INPUT> inputs;
    inputs.reserve((text.size() * 2) + 2);

    for (const wchar_t character : text) {
        INPUT keyDown{};
        keyDown.type = INPUT_KEYBOARD;
        keyDown.ki.wScan = character;
        keyDown.ki.dwFlags = KEYEVENTF_UNICODE;
        inputs.push_back(keyDown);

        INPUT keyUp = keyDown;
        keyUp.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        inputs.push_back(keyUp);
    }

    INPUT enterDown{};
    enterDown.type = INPUT_KEYBOARD;
    enterDown.ki.wVk = VK_RETURN;
    inputs.push_back(enterDown);

    INPUT enterUp = enterDown;
    enterUp.ki.dwFlags = KEYEVENTF_KEYUP;
    inputs.push_back(enterUp);

    const UINT sent = SendInput(
        static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));

    if (sent != inputs.size()) {
        lastError_ = GetLastError();
        return false;
    }

    lastError_ = ERROR_SUCCESS;
    return true;
}

bool KeyboardSender::sendTextAndEnterToWindow(
    const std::string& utf8Text,
    HWND targetWindow,
    HWND focusWindow) {
    const std::wstring wideText = utf8ToWide(utf8Text);
    if (wideText.empty() && !utf8Text.empty()) {
        lastError_ = GetLastError();
        return false;
    }

    if (!activateTargetWindow(targetWindow, focusWindow)) {
        return false;
    }

    return sendTextAndEnter(wideText);
}

DWORD KeyboardSender::lastError() const {
    return lastError_;
}

} // namespace webcam_qr
