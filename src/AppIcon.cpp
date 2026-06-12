#include "AppIcon.h"

#include <cstdint>
#include <vector>

namespace webcam_qr {

namespace {

constexpr std::uint32_t kBlue = 0xFF1877F2;
constexpr std::uint32_t kDarkBlue = 0xFF0B3D91;
constexpr std::uint32_t kWhite = 0xFFFFFFFF;

int clampInt(int value, int minimum, int maximum) {
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

int maxInt(int first, int second) {
    return first > second ? first : second;
}

void fillRect(
    std::uint32_t* pixels,
    int size,
    int left,
    int top,
    int width,
    int height,
    std::uint32_t color) {
    const int right = clampInt(left + width, 0, size);
    const int bottom = clampInt(top + height, 0, size);
    left = clampInt(left, 0, size);
    top = clampInt(top, 0, size);

    for (int y = top; y < bottom; ++y) {
        for (int x = left; x < right; ++x) {
            pixels[(y * size) + x] = color;
        }
    }
}

void drawFinder(std::uint32_t* pixels, int size, int x, int y, int block) {
    fillRect(pixels, size, x, y, block * 5, block * 5, kWhite);
    fillRect(pixels, size, x + block, y + block, block * 3, block * 3, kDarkBlue);
    fillRect(pixels, size, x + (block * 2), y + (block * 2), block, block, kWhite);
}

void drawQrMark(std::uint32_t* pixels, int size) {
    const int block = maxInt(1, size / 16);
    const int margin = maxInt(1, size / 8);

    drawFinder(pixels, size, margin, margin, block);
    drawFinder(pixels, size, size - margin - (block * 5), margin, block);
    drawFinder(pixels, size, margin, size - margin - (block * 5), block);

    fillRect(pixels, size, margin + (block * 7), margin + (block * 7), block * 2, block, kWhite);
    fillRect(pixels, size, margin + (block * 10), margin + (block * 7), block, block * 3, kWhite);
    fillRect(pixels, size, margin + (block * 7), margin + (block * 10), block, block, kWhite);
    fillRect(pixels, size, margin + (block * 9), margin + (block * 11), block * 3, block, kWhite);
    fillRect(pixels, size, margin + (block * 12), margin + (block * 9), block, block * 4, kWhite);
    fillRect(pixels, size, margin + (block * 6), margin + (block * 13), block * 2, block, kWhite);
}

} // namespace

HICON createAppIcon(int size) {
    if (size <= 0) {
        size = 32;
    }

    BITMAPV5HEADER bitmapHeader{};
    bitmapHeader.bV5Size = sizeof(bitmapHeader);
    bitmapHeader.bV5Width = size;
    bitmapHeader.bV5Height = -size;
    bitmapHeader.bV5Planes = 1;
    bitmapHeader.bV5BitCount = 32;
    bitmapHeader.bV5Compression = BI_BITFIELDS;
    bitmapHeader.bV5RedMask = 0x00FF0000;
    bitmapHeader.bV5GreenMask = 0x0000FF00;
    bitmapHeader.bV5BlueMask = 0x000000FF;
    bitmapHeader.bV5AlphaMask = 0xFF000000;

    void* rawPixels = nullptr;
    HDC screenDc = GetDC(nullptr);
    HBITMAP colorBitmap = CreateDIBSection(
        screenDc,
        reinterpret_cast<BITMAPINFO*>(&bitmapHeader),
        DIB_RGB_COLORS,
        &rawPixels,
        nullptr,
        0);
    ReleaseDC(nullptr, screenDc);

    if (colorBitmap == nullptr || rawPixels == nullptr) {
        return nullptr;
    }

    auto* pixels = static_cast<std::uint32_t*>(rawPixels);
    std::fill(pixels, pixels + (size * size), kBlue);
    drawQrMark(pixels, size);

    const int maskStrideBytes = ((size + 15) / 16) * 2;
    std::vector<unsigned char> maskBits(maskStrideBytes * size, 0);
    HBITMAP maskBitmap = CreateBitmap(size, size, 1, 1, maskBits.data());
    if (maskBitmap == nullptr) {
        DeleteObject(colorBitmap);
        return nullptr;
    }

    ICONINFO iconInfo{};
    iconInfo.fIcon = TRUE;
    iconInfo.hbmColor = colorBitmap;
    iconInfo.hbmMask = maskBitmap;

    HICON icon = CreateIconIndirect(&iconInfo);

    DeleteObject(colorBitmap);
    DeleteObject(maskBitmap);

    return icon;
}

} // namespace webcam_qr
