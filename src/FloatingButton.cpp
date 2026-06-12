#include "FloatingButton.h"

#include "Settings.h"

#include <gdiplus.h>

#include <cstdlib>
#include <string>
#include <vector>
#include <windowsx.h>

namespace webcam_qr {

namespace {

constexpr char kFloatingButtonClassName[] = "WebcamQRKeyboardFloatingButton";
constexpr char kFloatingButtonTitle[] = "QR";
constexpr int kButtonWidth = 112;
constexpr int kButtonHeight = 112;
constexpr int kButtonMargin = 18;
constexpr int kDragThresholdPixels = 4;
constexpr char kSettingsSection[] = "FloatingButton";
constexpr char kSettingsXKey[] = "X";
constexpr char kSettingsYKey[] = "Y";
constexpr char kSettingsVisibleKey[] = "Visible";
constexpr int kMissingPosition = -32000;

void setLastErrorValue(DWORD& target) {
    target = GetLastError();
    if (target == ERROR_SUCCESS) {
        target = ERROR_GEN_FAILURE;
    }
}

} // namespace

void GdiplusImageDeleter::operator()(Gdiplus::Image* image) const {
    delete image;
}

FloatingButton::~FloatingButton() {
    destroy();

    if (instance_ != nullptr) {
        UnregisterClassA(kFloatingButtonClassName, instance_);
    }
}

bool FloatingButton::create(HINSTANCE instance, HWND commandTarget, UINT commandId) {
    instance_ = instance;
    commandTarget_ = commandTarget;
    commandId_ = commandId;

    startGdiplus();
    loadIconImage();

    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = FloatingButton::windowProc;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursor(nullptr, IDC_HAND);
    windowClass.lpszClassName = kFloatingButtonClassName;

    if (!RegisterClassExA(&windowClass)) {
        const DWORD error = GetLastError();
        if (error != ERROR_CLASS_ALREADY_EXISTS) {
            lastError_ = error;
            return false;
        }
    }

    hwnd_ = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED,
        kFloatingButtonClassName,
        kFloatingButtonTitle,
        WS_POPUP | WS_VISIBLE,
        0,
        0,
        kButtonWidth,
        kButtonHeight,
        nullptr,
        nullptr,
        instance_,
        this);

    if (hwnd_ == nullptr) {
        setLastErrorValue(lastError_);
        return false;
    }

    restorePosition();
    renderLayered();
    setVisible(loadSavedVisibility());
    lastError_ = ERROR_SUCCESS;
    return true;
}

void FloatingButton::destroy() {
    if (hwnd_ == nullptr) {
        return;
    }

    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    iconImage_.reset();
    stopGdiplus();
}

void FloatingButton::setVisible(bool visible) {
    visible_ = visible;
    saveVisibility(visible_);

    if (hwnd_ == nullptr) {
        return;
    }

    ShowWindow(hwnd_, visible_ ? SW_SHOWNOACTIVATE : SW_HIDE);
}

void FloatingButton::toggleVisible() {
    setVisible(!visible_);
}

HWND FloatingButton::hwnd() const {
    return hwnd_;
}

bool FloatingButton::isVisible() const {
    return visible_;
}

DWORD FloatingButton::lastError() const {
    return lastError_;
}

LRESULT CALLBACK FloatingButton::windowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    FloatingButton* button = nullptr;

    if (message == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<CREATESTRUCTA*>(lParam);
        button = static_cast<FloatingButton*>(createStruct->lpCreateParams);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(button));
    } else {
        button = reinterpret_cast<FloatingButton*>(
            GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    }

    if (button != nullptr) {
        return button->handleMessage(hwnd, message, wParam, lParam);
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

LRESULT FloatingButton::handleMessage(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam) {
    switch (message) {
    case WM_PAINT:
        paint();
        return 0;
    case WM_LBUTTONDOWN: {
        POINT cursor{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ClientToScreen(hwnd, &cursor);
        startDrag(cursor);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (dragging_) {
            POINT cursor{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ClientToScreen(hwnd, &cursor);
            updateDrag(cursor);
        }
        return 0;
    case WM_LBUTTONUP:
        if (dragging_) {
            finishDrag();
        }
        return 0;
    case WM_CAPTURECHANGED:
        dragging_ = false;
        return 0;
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
        saveCurrentPosition();
        restorePosition();
        return 0;
    case WM_NCHITTEST:
        return HTCLIENT;
    default:
        break;
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

void FloatingButton::paint() {
    PAINTSTRUCT paintStruct{};
    BeginPaint(hwnd_, &paintStruct);
    EndPaint(hwnd_, &paintStruct);
    renderLayered();
}

bool FloatingButton::startGdiplus() {
    if (gdiplusStarted_) {
        return true;
    }

    Gdiplus::GdiplusStartupInput startupInput{};
    const Gdiplus::Status status =
        Gdiplus::GdiplusStartup(&gdiplusToken_, &startupInput, nullptr);

    gdiplusStarted_ = status == Gdiplus::Ok;
    return gdiplusStarted_;
}

void FloatingButton::stopGdiplus() {
    iconImage_.reset();

    if (!gdiplusStarted_) {
        return;
    }

    Gdiplus::GdiplusShutdown(gdiplusToken_);
    gdiplusStarted_ = false;
    gdiplusToken_ = 0;
}

void FloatingButton::loadIconImage() {
    if (!gdiplusStarted_) {
        return;
    }

    const std::wstring path = findIconImagePath();
    if (path.empty()) {
        return;
    }

    std::unique_ptr<Gdiplus::Image, GdiplusImageDeleter> image(
        new Gdiplus::Image(path.c_str()));
    if (image->GetLastStatus() != Gdiplus::Ok) {
        return;
    }

    iconImage_ = std::move(image);
}

std::wstring FloatingButton::findIconImagePath() const {
    std::vector<std::wstring> candidates;

    wchar_t modulePath[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, modulePath, MAX_PATH) > 0) {
        std::wstring directory = modulePath;
        const std::size_t slash = directory.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            directory.resize(slash);
            candidates.push_back(directory + L"\\assets\\floating_scan.png");
        }
    }

    wchar_t currentDirectory[MAX_PATH]{};
    if (GetCurrentDirectoryW(MAX_PATH, currentDirectory) > 0) {
        candidates.push_back(std::wstring(currentDirectory) + L"\\assets\\floating_scan.png");
    }

    for (const std::wstring& candidate : candidates) {
        const DWORD attributes = GetFileAttributesW(candidate.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            return candidate;
        }
    }

    return {};
}

void FloatingButton::renderLayered() {
    if (hwnd_ == nullptr || !gdiplusStarted_) {
        return;
    }

    HDC screenDc = GetDC(nullptr);
    HDC memoryDc = CreateCompatibleDC(screenDc);
    if (screenDc == nullptr || memoryDc == nullptr) {
        if (memoryDc != nullptr) {
            DeleteDC(memoryDc);
        }
        if (screenDc != nullptr) {
            ReleaseDC(nullptr, screenDc);
        }
        return;
    }

    BITMAPV5HEADER bitmapHeader{};
    bitmapHeader.bV5Size = sizeof(bitmapHeader);
    bitmapHeader.bV5Width = kButtonWidth;
    bitmapHeader.bV5Height = -kButtonHeight;
    bitmapHeader.bV5Planes = 1;
    bitmapHeader.bV5BitCount = 32;
    bitmapHeader.bV5Compression = BI_BITFIELDS;
    bitmapHeader.bV5RedMask = 0x00FF0000;
    bitmapHeader.bV5GreenMask = 0x0000FF00;
    bitmapHeader.bV5BlueMask = 0x000000FF;
    bitmapHeader.bV5AlphaMask = 0xFF000000;

    void* rawPixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(
        screenDc,
        reinterpret_cast<BITMAPINFO*>(&bitmapHeader),
        DIB_RGB_COLORS,
        &rawPixels,
        nullptr,
        0);

    if (bitmap == nullptr || rawPixels == nullptr) {
        DeleteDC(memoryDc);
        ReleaseDC(nullptr, screenDc);
        return;
    }

    HGDIOBJ previousBitmap = SelectObject(memoryDc, bitmap);

    Gdiplus::Graphics graphics(memoryDc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));

    if (iconImage_ != nullptr && iconImage_->GetLastStatus() == Gdiplus::Ok) {
        graphics.DrawImage(iconImage_.get(), 0, 0, kButtonWidth, kButtonHeight);
    } else {
        drawFallbackIcon(graphics);
    }

    RECT windowRect{};
    GetWindowRect(hwnd_, &windowRect);
    POINT destination{windowRect.left, windowRect.top};
    POINT source{0, 0};
    SIZE size{kButtonWidth, kButtonHeight};
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;

    UpdateLayeredWindow(
        hwnd_,
        screenDc,
        &destination,
        &size,
        memoryDc,
        &source,
        0,
        &blend,
        ULW_ALPHA);

    SelectObject(memoryDc, previousBitmap);
    DeleteObject(bitmap);
    DeleteDC(memoryDc);
    ReleaseDC(nullptr, screenDc);
}

void FloatingButton::drawFallbackIcon(Gdiplus::Graphics& graphics) {
    Gdiplus::SolidBrush background(Gdiplus::Color(255, 10, 29, 68));
    Gdiplus::Pen border(Gdiplus::Color(255, 72, 150, 255), 2.0f);
    graphics.FillRectangle(&background, 0, 0, kButtonWidth, kButtonHeight);
    graphics.DrawRectangle(&border, 1, 1, kButtonWidth - 2, kButtonHeight - 2);

    Gdiplus::FontFamily fontFamily(L"Segoe UI");
    Gdiplus::Font font(&fontFamily, 22.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 235, 245, 255));
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::RectF bounds(0.0f, 0.0f, static_cast<Gdiplus::REAL>(kButtonWidth), static_cast<Gdiplus::REAL>(kButtonHeight));
    graphics.DrawString(L"SCAN", -1, &font, bounds, &format, &textBrush);
}

void FloatingButton::restorePosition() {
    POINT savedPosition{};
    if (loadSavedPosition(savedPosition)) {
        positionAt(savedPosition);
        return;
    }

    positionNearBottomRight();
}

void FloatingButton::positionNearBottomRight() {
    RECT workArea{};
    if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0)) {
        workArea.left = 0;
        workArea.top = 0;
        workArea.right = GetSystemMetrics(SM_CXSCREEN);
        workArea.bottom = GetSystemMetrics(SM_CYSCREEN);
    }

    const int x = workArea.right - kButtonWidth - kButtonMargin;
    const int y = workArea.bottom - kButtonHeight - kButtonMargin;

    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        x,
        y,
        kButtonWidth,
        kButtonHeight,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void FloatingButton::positionAt(POINT position) {
    const POINT clampedPosition = clampPositionToWorkArea(position);

    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        clampedPosition.x,
        clampedPosition.y,
        kButtonWidth,
        kButtonHeight,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

POINT FloatingButton::clampPositionToWorkArea(POINT position) const {
    RECT workArea{};
    if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0)) {
        workArea.left = 0;
        workArea.top = 0;
        workArea.right = GetSystemMetrics(SM_CXSCREEN);
        workArea.bottom = GetSystemMetrics(SM_CYSCREEN);
    }

    const int minX = workArea.left;
    const int minY = workArea.top;
    const int maxX = workArea.right - kButtonWidth;
    const int maxY = workArea.bottom - kButtonHeight;

    if (position.x < minX) {
        position.x = minX;
    } else if (position.x > maxX) {
        position.x = maxX;
    }

    if (position.y < minY) {
        position.y = minY;
    } else if (position.y > maxY) {
        position.y = maxY;
    }

    return position;
}

bool FloatingButton::loadSavedPosition(POINT& position) const {
    const std::string path = settingsPath();
    if (path.empty()) {
        return false;
    }

    const int x = GetPrivateProfileIntA(
        kSettingsSection,
        kSettingsXKey,
        kMissingPosition,
        path.c_str());
    const int y = GetPrivateProfileIntA(
        kSettingsSection,
        kSettingsYKey,
        kMissingPosition,
        path.c_str());

    if (x == kMissingPosition || y == kMissingPosition) {
        return false;
    }

    position.x = x;
    position.y = y;
    return true;
}

void FloatingButton::saveCurrentPosition() {
    RECT windowRect{};
    if (!GetWindowRect(hwnd_, &windowRect)) {
        return;
    }

    POINT position{windowRect.left, windowRect.top};
    savePosition(clampPositionToWorkArea(position));
}

void FloatingButton::savePosition(POINT position) {
    const std::string path = settingsPath();
    if (path.empty()) {
        return;
    }

    const std::string x = std::to_string(position.x);
    const std::string y = std::to_string(position.y);

    WritePrivateProfileStringA(kSettingsSection, kSettingsXKey, x.c_str(), path.c_str());
    WritePrivateProfileStringA(kSettingsSection, kSettingsYKey, y.c_str(), path.c_str());
}

bool FloatingButton::loadSavedVisibility() const {
    const std::string path = settingsPath();
    if (path.empty()) {
        return true;
    }

    return GetPrivateProfileIntA(
        kSettingsSection,
        kSettingsVisibleKey,
        1,
        path.c_str()) != 0;
}

void FloatingButton::saveVisibility(bool visible) {
    const std::string path = settingsPath();
    if (path.empty()) {
        return;
    }

    WritePrivateProfileStringA(
        kSettingsSection,
        kSettingsVisibleKey,
        visible ? "1" : "0",
        path.c_str());
}

void FloatingButton::requestScan() {
    if (commandTarget_ == nullptr || commandId_ == 0) {
        return;
    }

    PostMessageA(commandTarget_, WM_COMMAND, MAKEWPARAM(commandId_, 0), 0);
}

void FloatingButton::startDrag(POINT cursor) {
    RECT windowRect{};
    GetWindowRect(hwnd_, &windowRect);

    dragging_ = true;
    movedDuringDrag_ = false;
    dragStartCursor_ = cursor;
    dragStartWindow_.x = windowRect.left;
    dragStartWindow_.y = windowRect.top;

    SetCapture(hwnd_);
}

void FloatingButton::updateDrag(POINT cursor) {
    const int deltaX = cursor.x - dragStartCursor_.x;
    const int deltaY = cursor.y - dragStartCursor_.y;

    if (abs(deltaX) > kDragThresholdPixels || abs(deltaY) > kDragThresholdPixels) {
        movedDuringDrag_ = true;
    }

    SetWindowPos(
        hwnd_,
        HWND_TOPMOST,
        dragStartWindow_.x + deltaX,
        dragStartWindow_.y + deltaY,
        0,
        0,
        SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void FloatingButton::finishDrag() {
    ReleaseCapture();
    dragging_ = false;

    if (!movedDuringDrag_) {
        requestScan();
        return;
    }

    saveCurrentPosition();
}

} // namespace webcam_qr
