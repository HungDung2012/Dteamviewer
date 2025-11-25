#include "InputHandler.hpp"
#include "Client.hpp"
#include <iostream>

// Khởi tạo các biến static
Client* InputHandler::pClientInstance = nullptr;
int InputHandler::remoteWidth = 1920;
int InputHandler::remoteHeight = 1080;
double InputHandler::displayScale = 1.0;
std::string InputHandler::currentWindowName = "";

InputHandler::InputHandler() {}

void InputHandler::install(const std::string& windowName, Client* pClient) {
    std::cout << "Installing OpenCV mouse callback for window: " << windowName << std::endl;
    pClientInstance = pClient;
    currentWindowName = windowName;
    
    // Đăng ký callback chuột với OpenCV
    cv::setMouseCallback(windowName, onMouse, nullptr);
    
    std::cout << "Mouse callback installed successfully!" << std::endl;
}

void InputHandler::uninstall() {
    std::cout << "Uninstalling mouse callback..." << std::endl;
    if (!currentWindowName.empty()) {
        cv::setMouseCallback(currentWindowName, nullptr, nullptr);
    }
    pClientInstance = nullptr;
}

void InputHandler::setRemoteScreenSize(int width, int height) {
    if (remoteWidth != width || remoteHeight != height) {
        remoteWidth = width;
        remoteHeight = height;
        std::cout << "Remote screen size set to: " << width << "x" << height << std::endl;
    }
}

void InputHandler::setDisplayScale(double scale) {
    displayScale = scale;
}

int InputHandler::convertKeyToVirtualKeyCode(int cvKey) {
    // cv::waitKey() trả về:
    // - Mã ASCII cho các phím chữ/số (a-z, A-Z, 0-9)
    // - Mã đặc biệt cho các phím function, arrow, etc.
    // - -1 nếu không có phím nào
    
    if (cvKey == -1 || cvKey == 255) {
        return 0; // Không có phím
    }
    
    // Phím chữ cái a-z (OpenCV trả về lowercase ASCII)
    if (cvKey >= 'a' && cvKey <= 'z') {
        return 'A' + (cvKey - 'a'); // VK_A to VK_Z (0x41-0x5A)
    }
    
    // Phím chữ cái A-Z
    if (cvKey >= 'A' && cvKey <= 'Z') {
        return cvKey; // Đã là VK code
    }
    
    // Phím số 0-9
    if (cvKey >= '0' && cvKey <= '9') {
        return cvKey; // VK_0 to VK_9 (0x30-0x39)
    }
    
    
    // Function keys (F1-F12)
    if (cvKey >= 0x70 && cvKey <= 0x7B) {
        return cvKey; // VK_F1 to VK_F12
    }
    
    // Arrow keys và navigation
    switch (cvKey) {
        case 0x250000: // Up arrow
            return VK_UP;
        case 0x280000: // Down arrow
            return VK_DOWN;
        case 0x260000: // Left arrow
            return VK_LEFT;
        case 0x270000: // Right arrow
            return VK_RIGHT;
        case 0x210000: // Page Up
            return VK_PRIOR;
        case 0x220000: // Page Down
            return VK_NEXT;
        case 0x230000: // End
            return VK_END;
        case 0x240000: // Home
            return VK_HOME;
        case 0x2E0000: // Delete
            return VK_DELETE;
        case 0x2D0000: // Insert
            return VK_INSERT;
    }
    
    // Common keys
    switch (cvKey) {
        case 27: return VK_ESCAPE;
        case 8: return VK_BACK;    // Backspace
        case 9: return VK_TAB;
        case 13: return VK_RETURN; // Enter
        case 32: return VK_SPACE;
        
        // Punctuation và special characters
        case '-': return VK_OEM_MINUS;
        case '=': return VK_OEM_PLUS;
        case '[': return VK_OEM_4;
        case ']': return VK_OEM_6;
        case '\\': return VK_OEM_5;
        case ';': return VK_OEM_1;
        case '\'': return VK_OEM_7;
        case ',': return VK_OEM_COMMA;
        case '.': return VK_OEM_PERIOD;
        case '/': return VK_OEM_2;
        case '`': return VK_OEM_3;
    }
    
    // Nếu không map được, thử dùng trực tiếp (có thể sai)
    std::cout << "Warning: Unknown key code from OpenCV: " << cvKey 
              << " (0x" << std::hex << cvKey << std::dec << ")" << std::endl;
    
    return cvKey;
}

// Callback chuột OpenCV
void InputHandler::onMouse(int event, int x, int y, int flags, void* userdata) {
    if (!pClientInstance) return;
    
    // Chuyển đổi tọa độ từ cửa sổ hiển thị sang tọa độ màn hình server gốc
    int remoteX = (int)(x / displayScale);
    int remoteY = (int)(y / displayScale);
    
    // Đảm bảo tọa độ nằm trong phạm vi
    remoteX = std::max(0, std::min(remoteX, remoteWidth - 1));
    remoteY = std::max(0, std::min(remoteY, remoteHeight - 1));
    
    json evt;
    
    // Xử lý các sự kiện chuột
    switch (event) {
        case cv::EVENT_MOUSEMOVE:
            evt["type"] = "mouse_move";
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_LBUTTONDOWN:
            std::cout << "Left button DOWN at display(" << x << ", " << y 
                      << ") -> remote(" << remoteX << ", " << remoteY << ")" << std::endl;
            evt["type"] = "mouse_click";
            evt["button"] = 0; // Left button
            evt["down"] = true;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_LBUTTONUP:
            std::cout << "Left button UP at display(" << x << ", " << y 
                      << ") -> remote(" << remoteX << ", " << remoteY << ")" << std::endl;
            evt["type"] = "mouse_click";
            evt["button"] = 0;
            evt["down"] = false;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_RBUTTONDOWN:
            std::cout << "Right button DOWN at display(" << x << ", " << y 
                      << ") -> remote(" << remoteX << ", " << remoteY << ")" << std::endl;

                      
            evt["type"] = "mouse_click";
            evt["button"] = 1; // Right button
            evt["down"] = true;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_RBUTTONUP:
            std::cout << "Right button UP at display(" << x << ", " << y 
                      << ") -> remote(" << remoteX << ", " << remoteY << ")" << std::endl;
            evt["type"] = "mouse_click";
            evt["button"] = 1;
            evt["down"] = false;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_MBUTTONDOWN:
            evt["type"] = "mouse_click";
            evt["button"] = 2; // Middle button
            evt["down"] = true;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_MBUTTONUP:
            evt["type"] = "mouse_click";
            evt["button"] = 2;
            evt["down"] = false;
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
            
        case cv::EVENT_MOUSEWHEEL:
            evt["type"] = "mouse_wheel";
            evt["delta"] = cv::getMouseWheelDelta(flags);
            evt["x"] = remoteX;
            evt["y"] = remoteY;
            pClientInstance->sendControlEvent(evt);
            break;
    }
}