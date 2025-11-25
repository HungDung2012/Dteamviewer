#pragma once
#include <cstdint>

// Loại tin nhắn
enum class MsgType : std::uint8_t {
    Error = 0,
    Control = 1, // Tin nhắn JSON điều khiển (chuột, phím)
    Screen = 2   // Tin nhắn hình ảnh (JPEG frame)
};

// Cấu trúc của phần header trong mỗi tin nhắn
#pragma pack(push, 1)
struct MessageHeader {
    MsgType type;
    std::uint32_t size; // Kích thước của payload theo sau
};
#pragma pack(pop)