#include "InputSimulator.hpp"
#include <iostream>

InputSimulator::InputSimulator() {
    screenWidth = GetSystemMetrics(SM_CXSCREEN);
    screenHeight = GetSystemMetrics(SM_CYSCREEN);
}

void InputSimulator::handleEvent(const json& event) {
    try {
        std::string type = event.at("type");

        if (type == "mouse_move") {
            simulateMouseMove(event.at("x"), event.at("y"));
        }
        else if (type == "mouse_click") {
            simulateMouseClick(event.at("button"), event.at("down"));
        }
        else if (type == "key_press") {
            simulateKeyPress(event.at("vk_code"), event.at("down"));
        }
        else if (type == "mouse_wheel") {
            simulateMouseWheel(event.at("delta"));
        }

    }
    catch (json::exception& e) {
        std::cerr << "JSON error in InputSimulator: " << e.what() << std::endl;
    }
}

void InputSimulator::simulateMouseMove(int x, int y) {
    // Windows mouse events cần được chuẩn hóa (0 đến 65535)
    // và dùng cờ MOUSEEVENTF_ABSOLUTE
    double fx = x * (65535.0 / screenWidth);
    double fy = y * (65535.0 / screenHeight);

    INPUT input = { 0 };
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE | MOUSEEVENTF_VIRTUALDESK;
    input.mi.dx = (LONG)fx;
    input.mi.dy = (LONG)fy;
    SendInput(1, &input, sizeof(INPUT));
}

void InputSimulator::simulateMouseClick(int button, bool down) {
    INPUT input = { 0 };
    input.type = INPUT_MOUSE;

    if (button == 0) { // Nút trái
        input.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    }
    else if (button == 1) { // Nút phải
        input.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
    }
    // (Bạn có thể thêm nút giữa...)

    SendInput(1, &input, sizeof(INPUT));
}

void InputSimulator::simulateKeyPress(int vkCode, bool down) {
    std::cout << "Simulating key: VK=" << vkCode << " (0x" << std::hex << vkCode << std::dec 
              << ") " << (down ? "DOWN" : "UP");
    
    // Hiển thị tên phím nếu có thể
    if (vkCode >= 'A' && vkCode <= 'Z') {
        std::cout << " [" << (char)vkCode << "]";
    }
    else if (vkCode >= '0' && vkCode <= '9') {
        std::cout << " [" << (char)vkCode << "]";
    }
    std::cout << std::endl;
    
    INPUT input = { 0 };
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vkCode;
    input.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    
    SendInput(1, &input, sizeof(INPUT));
}

void InputSimulator::simulateMouseWheel(int delta) {
    INPUT input = { 0 };
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_WHEEL;
    input.mi.mouseData = delta;
    
    SendInput(1, &input, sizeof(INPUT));
}