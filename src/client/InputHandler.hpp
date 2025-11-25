#pragma once
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#else
#error This InputHandler is for Windows only.
#endif

#include <opencv2/opencv.hpp>
#include "common/Protocol.hpp"

// Forward declaration
class Client;

class InputHandler {
public:
    InputHandler();

    // Đăng ký mouse callback cho OpenCV window
    static void install(const std::string& windowName, Client* pClient);

    // Gỡ callback
    static void uninstall();
    
    // Thiết lập kích thước màn hình server (gốc)
    static void setRemoteScreenSize(int width, int height);
    
    // Thiết lập tỷ lệ hiển thị (để chuyển đổi tọa độ)
    static void setDisplayScale(double scale);
    
    // Chuyển đổi mã phím từ OpenCV/ASCII sang Virtual Key Code
    static int convertKeyToVirtualKeyCode(int cvKey);

    // Con trỏ đến client để gửi sự kiện
    static Client* pClientInstance;

    // Kích thước cửa sổ remote (để chuẩn hóa tọa độ)
    static int remoteWidth;
    static int remoteHeight;
    
    // Tỷ lệ hiển thị hiện tại
    static double displayScale;

private:
    // OpenCV mouse callback (phải là static)
    static void onMouse(int event, int x, int y, int flags, void* userdata);
    
    // Lưu tên window
    static std::string currentWindowName;
};