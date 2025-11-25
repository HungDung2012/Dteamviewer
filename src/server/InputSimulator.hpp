#pragma once
#include "C:\Users\admin\source\repos\teamview\vendor\nlohmann\json.hpp"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#else
#error This InputSimulator is for Windows only.
#endif

using json = nlohmann::json;

class InputSimulator {
public:
    InputSimulator();

    // Phân tích tin nhắn JSON và thực thi
    void handleEvent(const json& event);

private:
    void simulateMouseMove(int x, int y);
    void simulateMouseClick(int button, bool down);
    void simulateKeyPress(int vkCode, bool down);
    void simulateMouseWheel(int delta);

    int screenWidth;
    int screenHeight;
};