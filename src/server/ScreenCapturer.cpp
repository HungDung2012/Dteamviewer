#include "ScreenCapturer.hpp"
#include <iostream>

ScreenCapturer::ScreenCapturer() {
    hScreenDC = GetDC(NULL);
    hMemDC = CreateCompatibleDC(hScreenDC);

    // Lấy kích thước màn hình
    screenWidth = GetSystemMetrics(SM_CXSCREEN);
    screenHeight = GetSystemMetrics(SM_CYSCREEN);

    std::cout << "ScreenCapturer initialized. Screen size: " 
              << screenWidth << "x" << screenHeight << std::endl;

    // Tạo một bitmap tương thích để giữ ảnh chụp
    hBitmap = CreateCompatibleBitmap(hScreenDC, screenWidth, screenHeight);
    hOldBitmap = SelectObject(hMemDC, hBitmap);
    
    if (!hBitmap) {
        std::cerr << "ERROR: Failed to create compatible bitmap!" << std::endl;
    }
}

ScreenCapturer::~ScreenCapturer() {
    SelectObject(hMemDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemDC);
    ReleaseDC(NULL, hScreenDC);
}

bool ScreenCapturer::capture(cv::Mat& dest) {
    // Sao chép màn hình vào hMemDC
    if (!BitBlt(hMemDC, 0, 0, screenWidth, screenHeight, hScreenDC, 0, 0, SRCCOPY)) {
        std::cerr << "ERROR: BitBlt failed! Error code: " << GetLastError() << std::endl;
        return false;
    }

    // Tạo một cv::Mat với kích thước và kiểu phù hợp
    dest.create(screenHeight, screenWidth, CV_8UC4); // 4 channels (BGRA)

    BITMAPINFOHEADER bi;
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = screenWidth;
    bi.biHeight = -screenHeight; // Yêu cầu GDI fill từ trên xuống
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = 0;
    bi.biXPelsPerMeter = 0;
    bi.biYPelsPerMeter = 0;
    bi.biClrUsed = 0;
    bi.biClrImportant = 0;

    // Lấy dữ liệu bitmap và sao chép vào cv::Mat
    int result = GetDIBits(hMemDC, hBitmap, 0, (UINT)screenHeight, dest.data, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
    if (result == 0) {
        std::cerr << "ERROR: GetDIBits failed! Error code: " << GetLastError() << std::endl;
        return false;
    }

    // GDI cung cấp ảnh BGRA (4 kênh). 
    // Chúng ta sẽ chuyển nó sang BGR (3 kênh) để nén JPEG hiệu quả hơn.
    cv::cvtColor(dest, dest, cv::COLOR_BGRA2BGR);

    // Debug: Kiểm tra xem ảnh có rỗng không
    if (dest.empty()) {
        std::cerr << "ERROR: Captured frame is empty!" << std::endl;
        return false;
    }

    return true;
}