#define WIN32_LEAN_AND_MEAN

// Fix for MSVC Boost.Asio source location issue
#ifndef BOOST_ASIO_DISABLE_SOURCE_LOCATION
#define BOOST_ASIO_DISABLE_SOURCE_LOCATION
#endif

#include <iostream>
#include <boost/asio.hpp>
#include <thread>
#include <windows.h>
#include "Client.hpp"
#include "InputHandler.hpp"
#include "common/Consts.hpp"

namespace net = boost::asio;

int main(int argc, char* argv[]) {
    // Host và port (ví dụ, bạn có thể đọc từ command line)
    const std::string host = "26.96.156.219"; // Kết nối đến localhost
    const std::uint16_t port = DEFAULT_PORT;

    try {
        net::io_context ioc;

        // Tạo Client (không cần SSL context nữa)
        auto client = std::make_shared<Client>(ioc);
        client->connect(host, port);

        // Chạy io_context trong một thread riêng
        std::thread ioc_thread([&ioc]() {
            try {
                ioc.run();
            }
            catch (std::exception& e) {
                std::cerr << "io_context exception: " << e.what() << std::endl;
            }
            });

        std::cout << "Starting main message loop..." << std::endl;

        // Tạo cửa sổ OpenCV ở main thread với khả năng resize
        cv::namedWindow(client->WINDOW_NAME, cv::WINDOW_NORMAL);
        
        // Đặt kích thước cửa sổ ban đầu (80% kích thước màn hình)
        // Có thể điều chỉnh theo ý muốn
        int initialWidth = 1280;  // Hoặc tính theo % màn hình
        int initialHeight = 720;
        cv::resizeWindow(client->WINDOW_NAME, initialWidth, initialHeight);
        
        std::cout << "OpenCV window created on main thread (resizable, " 
                  << initialWidth << "x" << initialHeight << ")" << std::endl;

        // Cài đặt mouse callback để bắt sự kiện từ cửa sổ OpenCV
        InputHandler::install(client->WINDOW_NAME, client.get());
        std::cout << "Input handler installed." << std::endl;

        // --- Main thread loop ---
        // Main thread sẽ:
        // 1. Lấy frame mới từ client và hiển thị (OpenCV)
        // 2. Xử lý Windows messages (cho Input Hooks)
        // 3. Kiểm tra phím thoát

        cv::Mat display_frame;
        cv::Mat scaled_frame;  // Frame sau khi scale để hiển thị
        MSG msg;
        
        while (true) {
            // 1. Lấy và hiển thị frame mới (nếu có)
            if (client->getLatestFrame(display_frame)) {
                // Lưu kích thước gốc của màn hình server
                if (display_frame.rows > 0 && display_frame.cols > 0) {
                    InputHandler::setRemoteScreenSize(display_frame.cols, display_frame.rows);
                    
                    // Lấy kích thước cửa sổ hiện tại
                    cv::Rect windowRect = cv::getWindowImageRect(client->WINDOW_NAME);
                    int windowWidth = windowRect.width;
                    int windowHeight = windowRect.height;
                    
                    // Nếu cửa sổ chưa có kích thước hợp lệ, dùng kích thước mặc định
                    if (windowWidth <= 0 || windowHeight <= 0) {
                        windowWidth = initialWidth;
                        windowHeight = initialHeight;
                    }
                    
                    // Scale frame để fit với cửa sổ, giữ nguyên tỷ lệ khung hình
                    double scaleX = (double)windowWidth / display_frame.cols;
                    double scaleY = (double)windowHeight / display_frame.rows;
                    double scale = std::min(scaleX, scaleY); // Giữ tỷ lệ, không méo
                    
                    int scaledWidth = (int)(display_frame.cols * scale);
                    int scaledHeight = (int)(display_frame.rows * scale);
                    
                    // Resize với INTER_LINEAR cho chất lượng tốt hơn
                    cv::resize(display_frame, scaled_frame, cv::Size(scaledWidth, scaledHeight), 
                               0, 0, cv::INTER_LINEAR);
                    
                    // Lưu tỷ lệ scale cho việc chuyển đổi tọa độ chuột
                    InputHandler::setDisplayScale(scale);
                    
                    cv::imshow(client->WINDOW_NAME, scaled_frame);
                }
            }

            // 2. Xử lý Windows messages
            if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT)
                    break;
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }

            // 3. Update OpenCV window và kiểm tra phím
            int key = cv::waitKey(1);
            if (key == 27) { // ESC
                std::cout << "ESC pressed, exiting." << std::endl;
                break;
            }
            else if (key >= 0 && key != 255) { // Phím khác được nhấn
                // Chuyển đổi từ OpenCV key code sang Virtual Key Code
                int vkCode = InputHandler::convertKeyToVirtualKeyCode(key);
                
                if (vkCode > 0) {
                    std::cout << "Key pressed: OpenCV=" << key << " -> VK=" << vkCode 
                              << " ('" << (char)(key >= 32 && key < 127 ? key : '?') << "')" << std::endl;
                    
                    // Gửi sự kiện keyboard (keydown)
                    json keyEvent;
                    keyEvent["type"] = "key_press";
                    keyEvent["vk_code"] = vkCode;
                    keyEvent["down"] = true;
                    client->sendControlEvent(keyEvent);
                    
                    // Ngay sau đó gửi keyup
                    keyEvent["down"] = false;
                    client->sendControlEvent(keyEvent);
                }
            }
        }

        // Dọn dẹp
        InputHandler::uninstall();
        std::cout << "Stopping io_context..." << std::endl;
        ioc.stop();
        if (ioc_thread.joinable()) {
            ioc_thread.join();
        }

    }
    catch (std::exception& e) {
        std::cerr << "Exception in main: " << e.what() << std::endl;
    }

    return 0;
}