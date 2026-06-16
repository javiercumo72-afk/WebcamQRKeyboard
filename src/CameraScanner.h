#pragma once

#include <opencv2/core.hpp>
#include <opencv2/objdetect.hpp>
#include <opencv2/videoio.hpp>

#include <optional>
#include <string>

namespace webcam_qr {

class CameraScanner {
public:
    enum class ScanStatus {
        Success,
        Cancelled,
        CameraOpenFailed,
        FrameReadFailed
    };

    struct ScanResult {
        ScanStatus status = ScanStatus::Cancelled;
        std::string text;
    };

    explicit CameraScanner(int cameraIndex);

    ScanResult scanOnce();
    int cameraIndex() const;

private:
    bool open();
    void close();
    std::optional<std::string> detectQr(cv::Mat& frame);

    int cameraIndex_;
    cv::VideoCapture camera_;
    cv::QRCodeDetector qrDetector_;
    std::string windowName_;
};

} // namespace webcam_qr
