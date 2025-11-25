#pragma once
#include <opencv2/opencv.hpp>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#else
#error This ScreenCapturer is for Windows only.
#endif

class ScreenCapturer {
public:
    ScreenCapturer();
    ~ScreenCapturer();

    // Chụp toàn bộ màn hình và lưu vào 'dest'
    bool capture(cv::Mat& dest);

private:
    HDC hScreenDC;
    HDC hMemDC;
    HBITMAP hBitmap;
    HGDIOBJ hOldBitmap;
    int screenWidth;
    int screenHeight;
};