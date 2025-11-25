# BÀI TẬP LỚN: LẬP TRÌNH MẠNG  

## TeamView - Ứng dụng Điều khiển Máy tính từ xa (Remote Desktop)



## 🧑‍💻 THÔNG TIN NHÓM

| STT | Họ và Tên | MSSV | Email | Đóng góp |
|-----|-----------|------|-------|----------|
| 1 | Nguyễn Tuấn Anh | B22DCVT026 | anhnguyentuan510@gmail.com | Xây dụng kết nối server-client, xử lý từng loại dữ liệu nhận được trên server|
| 2 | Chu Hưng Dũng | B22DCCN123 | dungchuhung@gmail.com | xây dựng kết nối client-server, xử lý gửi từng loại dữ liệu lên server |
| 3 | Nguyễn Trọng Bình | B22DCDT040 | binh20032912@gmail.com | Xây dựng chức xử lý các thao tác: chuột, chụp màn hình, bàn phím |

**Tên nhóm:** Nhóm 01 – Lập trình mạng  
**Chủ đề đã đăng ký:** Xây dựng ứng dụng điều khiển máy tính từ xa (Remote Desktop) thời gian thực.



## 🧠 MÔ TẢ HỆ THỐNG

TeamView là một ứng dụng Remote Desktop cho phép người dùng điều khiển một máy tính từ xa qua mạng LAN/WAN với độ trễ thấp.

### **Kiến trúc hệ thống:**

* **Server (Máy bị điều khiển):** 
  - Chạy trên máy cần được điều khiển từ xa
  - Liên tục chụp màn hình (Windows GDI) và nén thành JPEG
  - Gửi stream video (125 FPS) qua TCP đến Client
  - Nhận lệnh điều khiển JSON (chuột, phím) từ Client
  - Mô phỏng các thao tác input trên máy local bằng Windows `SendInput()` API

* **Client (Máy điều khiển):** 
  - Kết nối đến Server qua TCP
  - Nhận và hiển thị stream video từ Server (OpenCV window)
  - Bắt sự kiện chuột/phím trên cửa sổ hiển thị
  - Chuyển đổi tọa độ và gửi lệnh điều khiển JSON đến Server
  - Hỗ trợ resize window với tự động scale mapping

* **Protocol & Giao tiếp:** 
  - Giao thức TCP tùy chỉnh với cấu trúc **Header + Payload**
  - 2 loại message: `Screen` (JPEG frame) và `Control` (JSON events)
  - Asynchronous I/O với Boost.Asio (strand-based thread safety)

### **Luồng hoạt động:**

```
┌─────────────────┐                                    ┌─────────────────┐
│     CLIENT      │◄──────── TCP Stream ──────────────►│     SERVER      │
│ (Máy điều khiển)│                                    │(Máy bị điều khiển)│
└─────────────────┘                                    └─────────────────┘
        │                                                       │
        │                                                       │
        ├─► 1. Hiển thị stream JPEG ◄───────────────────────┬─┤
        │      (OpenCV imshow)                                │
        │                                              2. Chụp màn hình
        │                                              (GDI BitBlt + imencode)
        │                                                     │
        ├─► 3. Bắt sự kiện chuột/phím                        │
        │      (OpenCV callback)                              │
        │                                                     │
        └─► 4. Gửi JSON Control Events ─────────────────────►├─┤
              {"type": "mouse_click", ...}                   │
                                                      5. Mô phỏng Input
                                                      (SendInput API)
```

**Sơ đồ hệ thống:**

![System Diagram](./statics/diagram.png)---

## ⚙️ CÔNG NGHỆ SỬ DỤNG

| Thành phần | Công nghệ | Mục đích sử dụng |
|------------|-----------|------------------|
| **Ngôn ngữ** | C++17 | Ngôn ngữ chính, hiệu năng cao cho real-time streaming |
| **Networking** | Boost.Asio 1.71+ | I/O bất đồng bộ, TCP socket, strand-based concurrency |
| **Video Processing** | OpenCV 4.x | Screen capture (GDI), JPEG encode/decode, image display |
| **Data Format** | nlohmann-json 3.x | Serialization/deserialization các control events |
| **Build System** | CMake 3.15+ | Cross-platform build configuration |
| **Package Manager** | vcpkg | Quản lý dependencies (Boost, OpenCV, nlohmann-json) |

## 🚀 HƯỚNG DẪN CHẠY DỰ ÁN


### **Clone repository**
```bash
git clone https://github.com/jnp2018/mid-project-123026040.git
cd mid-project-123026040
```


### **Cài đặt dependencies qua vcpkg**

Nếu chưa có vcpkg, khởi tạo:
```bash
cd vcpkg
.\bootstrap-vcpkg.bat
```

Tiếp tục:
```bash
.\vcpkg\vcpkg install boost-asio:x64-windows
.\vcpkg\vcpkg install boost-system:x64-windows
.\vcpkg\vcpkg install opencv:x64-windows
.\vcpkg\vcpkg install nlohmann-json:x64-windows
```


### **Build project**
```bash
# Configure
cmake --preset=default

# Build
cmake --build out/build/default --config Release
```

### **Chạy Server**
( Lưu ý: để 2 máy có thể kết nối được với nhau cần 1 server trung gian (Ở đây, nhóm sử dụng radmin vpn). Trên máy muốn điều khiển, **chỉnh sửa IP trong `src/client/main.cpp`**

Trên máy muốn bị điều khiển từ xa:
```bash
cd out/build/x64-Release
.\server.exe
```

### **Chạy Client**

```bash
cd out/build/default/Release
.\client.exe
```

## � GIAO TIẾP & PROTOCOL

### **Message Types**

| Type | Value | Direction | Payload | Mô tả |
|------|-------|-----------|---------|-------|
| `Screen` | 2 | Server → Client | JPEG binary | Frame màn hình đã nén |
| `Control` | 1 | Client → Server | JSON string | Lệnh điều khiển input |


## 🧩 CẤU TRÚC DỰ ÁN

```
teamview/
├── README.md                   # File này
├── CMakeLists.txt              # Build configuration
├── CMakePresets.json           # CMake presets cho VS Code
├── src/
│   ├── server/
│   │   ├── main.cpp           # Server entry point
│   │   ├── Server.cpp/hpp     # TCP acceptor logic
│   │   ├── ClientSession.cpp/hpp  # Per-client handler
│   │   ├── ScreenCapturer.cpp/hpp # GDI screen capture
│   │   └── InputSimulator.cpp/hpp # SendInput wrapper
│   │
│   └── client/
│       ├── main.cpp           # Client entry point + UI loop
│       ├── Client.cpp/hpp     # TCP connection + stream receiver
│       ├── InputHandler.cpp/hpp   # Mouse/keyboard capture
│       └── ScreenReceiver.cpp/hpp # (Integrated in Client)
│
├── vendor/
│   └── nlohmann/
│       └── json.hpp           # Single-header JSON library
│
├── vcpkg/                     # Dependency manager
│   ├── bootstrap-vcpkg.bat
│   └── ...
│
└── out/                       # CMake build output (gitignored)
```


## 🧩 HƯỚNG PHÁT TRIỂN THÊM

### **Tính năng mở rộng:**
> Nêu ý tưởng mở rộng hoặc cải tiến hệ thống.

- [ ] Cải thiện giao diện người dùng
- [ ] Tích hợp bảo mật
- [ ] Thêm tính năng xác thực và phân quyền
- [ ] Tối ưu hóa hiệu suất
- [ ] Triển khai trên cloud



## 📚 TÀI LIỆU THAM KHẢO

1. **Boost.Asio Documentation**: https://www.boost.org/doc/libs/1_85_0/doc/html/boost_asio.html
2. **OpenCV Documentation**: https://docs.opencv.org/4.x/
3. **Windows SendInput API**: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput
4. **nlohmann-json**: https://json.nlohmann.me/
5. **CMake Documentation**: https://cmake.org/documentation/
6. **vcpkg Package Manager**: https://vcpkg.io/




## 👥 TEAM CONTRIBUTORS

Developed with ❤️ by **Nhóm 01 - Lập trình mạng**

- GitHub: [Link to repository]
- Contact: anhnguyentuan510@gmail.com

**© 2025 TeamView Project - All Rights Reserved**
