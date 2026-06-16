#include "CameraScanner.h"

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include <windows.h>

#include <iostream>
#include <vector>

namespace webcam_qr {

namespace {

constexpr int kPreviewWidth = 960;
constexpr int kPreviewHeight = 720;
constexpr int kPreviewMargin = 80;

void drawQrOutline(cv::Mat& frame, const cv::Mat& points) {
    const int pointCount = points.checkVector(2, CV_32F);
    if (pointCount < 4) {
        return;
    }

    const auto* rawPoints = points.ptr<cv::Point2f>();
    std::vector<cv::Point> corners;
    corners.reserve(4);

    for (int i = 0; i < 4; ++i) {
        corners.emplace_back(cvRound(rawPoints[i].x), cvRound(rawPoints[i].y));
    }

    cv::polylines(frame, corners, true, cv::Scalar(0, 255, 0), 2);
}

bool isEscapePressed() {
    return (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
}

void showPreviewWindowInFront(const std::string& windowName) {
    cv::setWindowProperty(windowName, cv::WND_PROP_TOPMOST, 1);
    cv::resizeWindow(windowName, kPreviewWidth, kPreviewHeight);
    cv::moveWindow(windowName, kPreviewMargin, kPreviewMargin);
    cv::waitKey(1);

    HWND window = FindWindowA(nullptr, windowName.c_str());
    if (window == nullptr) {
        return;
    }

    ShowWindow(window, SW_SHOWNORMAL);
    SetWindowPos(
        window,
        HWND_TOPMOST,
        kPreviewMargin,
        kPreviewMargin,
        kPreviewWidth,
        kPreviewHeight,
        SWP_SHOWWINDOW);
    SetForegroundWindow(window);
}

} // namespace

CameraScanner::CameraScanner(int cameraIndex)
    : cameraIndex_(cameraIndex),
      windowName_("Webcam " + std::to_string(cameraIndex)) {}

int CameraScanner::cameraIndex() const {
    return cameraIndex_;
}

bool CameraScanner::open() {
    if (camera_.isOpened()) {
        return true;
    }

    return camera_.open(cameraIndex_, cv::CAP_ANY);
}

void CameraScanner::close() {
    if (camera_.isOpened()) {
        camera_.release();
    }

    cv::destroyWindow(windowName_);
}

std::optional<std::string> CameraScanner::detectQr(cv::Mat& frame) {
    cv::Mat qrPoints;
    const std::string qrText = qrDetector_.detectAndDecode(frame, qrPoints);

    if (qrText.empty()) {
        return std::nullopt;
    }

    drawQrOutline(frame, qrPoints);

    return qrText;
}

CameraScanner::ScanResult CameraScanner::scanOnce() {
    if (!open()) {
        std::cerr << "Could not open webcam " << cameraIndex_ << ".\n";
        return {ScanStatus::CameraOpenFailed, {}};
    }

    cv::namedWindow(windowName_, cv::WINDOW_NORMAL | cv::WINDOW_KEEPRATIO);

    cv::Mat frame;
    bool previewWindowRaised = false;

    while (true) {
        if (!camera_.read(frame) || frame.empty()) {
            std::cerr << "Could not read a frame from webcam " << cameraIndex_ << ".\n";
            close();
            return {ScanStatus::FrameReadFailed, {}};
        }

        const auto qrText = detectQr(frame);
        cv::imshow(windowName_, frame);
        if (!previewWindowRaised) {
            showPreviewWindowInFront(windowName_);
            previewWindowRaised = true;
        }

        if (qrText.has_value()) {
            cv::waitKey(250);
            close();
            return {ScanStatus::Success, qrText.value()};
        }

        const int key = cv::waitKey(10);
        const bool escapePressed = ((key & 0xFF) == 27) || isEscapePressed();
        const bool windowClosed = cv::getWindowProperty(windowName_, cv::WND_PROP_VISIBLE) < 1;

        if (escapePressed || windowClosed) {
            break;
        }
    }

    close();

    return {ScanStatus::Cancelled, {}};
}

} // namespace webcam_qr
