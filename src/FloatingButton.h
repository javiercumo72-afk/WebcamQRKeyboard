#pragma once

#include <windows.h>

#include <memory>
#include <string>

namespace Gdiplus {
class Graphics;
class Image;
} // namespace Gdiplus

namespace webcam_qr {

struct GdiplusImageDeleter {
    void operator()(Gdiplus::Image* image) const;
};

class FloatingButton {
public:
    FloatingButton() = default;
    ~FloatingButton();

    FloatingButton(const FloatingButton&) = delete;
    FloatingButton& operator=(const FloatingButton&) = delete;

    bool create(HINSTANCE instance, HWND commandTarget, UINT commandId);
    void destroy();
    void setVisible(bool visible);
    void toggleVisible();

    HWND hwnd() const;
    bool isVisible() const;
    DWORD lastError() const;

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    LRESULT handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    void paint();
    bool startGdiplus();
    void stopGdiplus();
    void loadIconImage();
    std::wstring findIconImagePath() const;
    void renderLayered();
    void drawFallbackIcon(Gdiplus::Graphics& graphics);
    void restorePosition();
    void positionNearBottomRight();
    void positionAt(POINT position);
    POINT clampPositionToWorkArea(POINT position) const;
    bool loadSavedPosition(POINT& position) const;
    void saveCurrentPosition();
    void savePosition(POINT position);
    bool loadSavedVisibility() const;
    void saveVisibility(bool visible);
    void requestScan();
    void startDrag(POINT cursor);
    void updateDrag(POINT cursor);
    void finishDrag();

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    HWND commandTarget_ = nullptr;
    UINT commandId_ = 0;
    ULONG_PTR gdiplusToken_ = 0;
    bool gdiplusStarted_ = false;
    std::unique_ptr<Gdiplus::Image, GdiplusImageDeleter> iconImage_;
    bool visible_ = true;
    bool dragging_ = false;
    bool movedDuringDrag_ = false;
    POINT dragStartCursor_{};
    POINT dragStartWindow_{};
    DWORD lastError_ = ERROR_SUCCESS;
};

} // namespace webcam_qr
