# MODULE CLIENT

> 📘 **Client Component** - Máy điều khiển từ xa (Remote Desktop Controller)

Client là thành phần chạy trên máy người dùng muốn điều khiển một máy tính từ xa. Client kết nối đến Server, nhận stream video màn hình, hiển thị trong cửa sổ OpenCV, và gửi các lệnh điều khiển chuột/phím đến Server.

---

## 🎯 MỤC TIÊU

Client chịu trách nhiệm:

### **1. Connection Management**
- ✅ Kết nối TCP đến Server qua IP:Port
- ✅ Async DNS resolution với Boost.Asio
- ✅ Automatic reconnection handling (future)
- ✅ Graceful disconnect (ESC key)

### **2. Video Stream Reception**
- ✅ Nhận JPEG frame stream từ Server
- ✅ Decode với `cv::imdecode()` 
- ✅ Thread-safe frame caching với mutex
- ✅ Display trong OpenCV window với auto-scaling
- ✅ Resizable window với aspect ratio preservation

### **3. Input Capture & Transmission**
- ✅ Bắt sự kiện chuột qua `cv::setMouseCallback()`
- ✅ Bắt sự kiện phím qua `cv::waitKey()`
- ✅ Chuyển đổi tọa độ display → remote (scale mapping)
- ✅ Convert OpenCV key codes → Windows VK codes
- ✅ Gửi JSON control events đến Server
- ✅ Async write queue để tránh blocking

### **4. UI/UX**
- ✅ Resizable window (1280x720 default)
- ✅ Real-time scaling với coordinate mapping
- ✅ Smooth rendering với INTER_LINEAR interpolation
- ✅ ESC to exit

---

## 🏗️ KIẾN TRÚC COMPONENTS

```
Client Module
│
├── main.cpp
│   ├─► Main thread: UI Loop
│   │   ├─► cv::namedWindow() - Create window
│   │   ├─► getLatestFrame() - Fetch decoded frames
│   │   ├─► cv::resize() - Scale to window size
│   │   ├─► cv::imshow() - Display frame
│   │   ├─► cv::waitKey() - Capture keyboard
│   │   └─► ESC to exit
│   │
│   └─► IO thread: Network operations
│       └─► io_context.run()
│
├── Client.cpp/hpp
│   ├─► TCP Connection Manager
│   ├─► Dual Async Loops:
│   │   ├─► Read Loop: Receive JPEG stream
│   │   │   ├─► do_read_header() - Read MessageHeader
│   │   │   ├─► do_read_body() - Read JPEG data
│   │   │   ├─► cv::imdecode() - Decode to cv::Mat
│   │   │   └─► Frame caching (thread-safe)
│   │   │
│   │   └─► Write Loop: Send control events
│   │       ├─► sendControlEvent() - Queue JSON
│   │       ├─► do_write_control_message()
│   │       └─► async_write() - Send to server
│   │
│   └─► Thread-safety:
│       ├─► Strand executor (Asio)
│       ├─► Mutex for frame cache
│       └─► Atomic flag for new frames
│
└── InputHandler.cpp/hpp
    ├─► Static Mouse Callback
    │   ├─► cv::setMouseCallback() registration
    │   ├─► Coordinate transformation (display→remote)
    │   │   └─► remoteX = displayX / scale
    │   ├─► Generate JSON events:
    │   │   ├─► mouse_move
    │   │   ├─► mouse_click (L/R/M button)
    │   │   └─► mouse_wheel
    │   └─► Call Client::sendControlEvent()
    │
    └─► Keyboard Converter
        ├─► convertKeyToVirtualKeyCode()
        ├─► Map OpenCV codes → VK_xxx
        └─► Handle special keys (arrows, F-keys, etc.)
```

---

## ⚙️ CÔNG NGHỆ SỬ DỤNG

| Thành phần | Công nghệ | Chi tiết |
|------------|-----------|----------|
| **Ngôn ngữ** | C++17 | Smart pointers, lambdas, atomics |
| **Networking** | Boost.Asio | Async TCP client, resolver, strand |
| **Video Display** | OpenCV 4.x | `cv::imdecode()`, `cv::imshow()`, `cv::resize()` |
| **Window System** | OpenCV HighGUI | `cv::namedWindow()`, `cv::setMouseCallback()` |
| **Input Capture** | OpenCV + Win32 | `cv::waitKey()`, `PeekMessage()` |
| **Data Format** | nlohmann-json | JSON serialization cho events |
| **Concurrency** | std::thread + mutex | Main thread (UI) + IO thread (network) |

---

## 🔄 LUỒNG HOẠT ĐỘNG

### **1. Startup & Connection**
```cpp
main()
  ├─► Create io_context
  ├─► Create Client(ioc)
  ├─► client->connect(host, port)
  │   └─► async_resolve() → async_connect()
  │
  ├─► Start IO thread: ioc.run()
  └─► Main thread: UI loop
```

### **2. Receive Stream Loop (IO Thread)**
```
do_read_header():
  ┌────────────────────────────┐
  │ 1. async_read() 5 bytes    │ ──► MessageHeader
  │    [type: 1][size: 4]      │
  ├────────────────────────────┤
  │ 2. Check type == Screen    │
  └────────────────────────────┘
       │
       ▼
do_read_body(header.size):
  ┌────────────────────────────┐
  │ 3. async_read() JPEG data  │ ──► vector<char>
  ├────────────────────────────┤
  │ 4. cv::imdecode()          │ ──► cv::Mat
  ├────────────────────────────┤
  │ 5. Lock mutex              │
  │    frame_cache_ = frame    │ ──► Thread-safe cache
  │    has_new_frame_ = true   │
  └────────────────────────────┘
       │
       └─► do_read_header() (Repeat)
```

### **3. Display Loop (Main Thread)**
```
while(true):
  ┌────────────────────────────┐
  │ 1. getLatestFrame()        │ ──► Fetch from cache (mutex)
  ├────────────────────────────┤
  │ 2. Calculate scale         │ ──► Fit to window, keep aspect
  │    scale = min(scaleX, Y)  │
  ├────────────────────────────┤
  │ 3. cv::resize()            │ ──► INTER_LINEAR
  ├────────────────────────────┤
  │ 4. cv::imshow()            │ ──► Display in window
  ├────────────────────────────┤
  │ 5. cv::waitKey(1)          │ ──► Capture keyboard
  │    └─► Send key_press JSON │
  ├────────────────────────────┤
  │ 6. PeekMessage()           │ ──► Windows message pump
  └────────────────────────────┘
       │
       └─► ESC → Exit
```

### **4. Input Handling**

#### **Mouse Events:**
```
User clicks on window
  └─► OpenCV mouse callback
      ├─► onMouse(event, x, y, flags)
      ├─► Calculate remote coords:
      │   remoteX = displayX / scale
      │   remoteY = displayY / scale
      ├─► Clamp to remote screen size
      ├─► Create JSON:
      │   {"type": "mouse_click", "button": 0, 
      │    "down": true, "x": 1024, "y": 768}
      └─► client->sendControlEvent(json)
```

#### **Keyboard Events:**
```
User presses key
  └─► cv::waitKey(1) returns key code
      ├─► convertKeyToVirtualKeyCode(cvKey)
      │   ├─► Map 'a'-'z' → VK_A-VK_Z
      │   ├─► Map special keys (arrows, F-keys)
      │   └─► Return VK code
      ├─► Create JSON:
      │   {"type": "key_press", "vk_code": 65, "down": true}
      ├─► Send keydown event
      └─► Send keyup event
```

---

## 🚀 HƯỚNG DẪN CHẠY

### **Yêu cầu:**
- Windows 10/11 (64-bit)
- Visual Studio 2019+ hoặc MinGW-w64
- CMake 3.15+
- Server đã chạy và lắng nghe trên mạng
- Đã build project (xem root README.md)

---

### **Bước 1: Cấu hình Server IP**

Mở file `src/client/main.cpp` và sửa địa chỉ Server:

```cpp
const std::string host = "192.168.1.100"; // IP của máy Server
const std::uint16_t port = DEFAULT_PORT;  // 12345
```

**Các options:**
- `"127.0.0.1"` - Localhost (test trên cùng máy)
- `"192.168.x.x"` - LAN IP
- `"26.96.156.219"` - Hamachi/VPN IP

---

### **Bước 2: Build lại (nếu sửa code)**

```powershell
cmake --build out/build/default --config Release
```

---

### **Bước 3: Chạy Client**

```powershell
cd out\build\default\Release
.\client.exe
```

**Output mong đợi:**
```
   TeamView Client
Connecting to 192.168.1.100:12345...

Connected to server successfully!

Starting main message loop...
OpenCV window created on main thread (resizable, 1280x720)
Input handler installed.
First header received! Type: 2, Size: 45678 bytes
Reading first frame body (45678 bytes)...
First frame decoded successfully! Screen size: 1920x1080
Stream is now active!
```

---

### **Bước 4: Sử dụng**

Khi cửa sổ "Remote Desktop Stream" hiện ra:

#### **Điều khiển chuột:**
- 🖱️ **Di chuyển chuột** trên cửa sổ → Con trỏ trên Server di chuyển
- 🖱️ **Click trái** → Thực hiện click trên Server
- 🖱️ **Click phải** → Right-click menu trên Server
- 🖱️ **Cuộn chuột** → Scroll trên Server

#### **Điều khiển phím:**
- ⌨️ **Gõ chữ** → Nhập text trên Server
- ⌨️ **Phím mũi tên** → Di chuyển cursor
- ⌨️ **F1-F12** → Function keys
- ⌨️ **ESC** → Ngắt kết nối và thoát

#### **Resize window:**
- 🪟 Kéo góc cửa sổ để resize
- Tọa độ chuột sẽ tự động scale đúng

---

### **Bước 5: Thoát**

Nhấn **ESC** hoặc đóng cửa sổ.

**Output:**
```
ESC pressed, exiting.
Stopping io_context...
```

---

## 📡 PROTOCOL & MESSAGES

### **Outgoing: Control Events (Client → Server)**

Client gửi các JSON events qua TCP:

#### **1. Mouse Move**
```json
{
  "type": "mouse_move",
  "x": 1024,
  "y": 768
}
```

#### **2. Mouse Click**
```json
{
  "type": "mouse_click",
  "button": 0,      // 0=Left, 1=Right, 2=Middle
  "down": true,     // true=Press, false=Release
  "x": 500,
  "y": 300
}
```

#### **3. Mouse Wheel**
```json
{
  "type": "mouse_wheel",
  "delta": 120,     // +120=Up, -120=Down
  "x": 640,
  "y": 480
}
```

#### **4. Keyboard**
```json
{
  "type": "key_press",
  "vk_code": 65,    // Windows Virtual Key Code
  "down": true      // true=KeyDown, false=KeyUp
}
```

**Message Format:**
```
[Header: 5 bytes]
  type: 0x01 (Control)
  size: <json_length>
[Payload: JSON string]
  {"type":"mouse_click",...}
```

---

### **Incoming: Screen Frames (Server → Client)**

Client nhận JPEG frames:

```
[Header: 5 bytes]
  type: 0x02 (Screen)
  size: <jpeg_size>
[Payload: JPEG binary data]
  <compressed image>
```

**Processing:**
1. `async_read()` header
2. `async_read()` JPEG data
3. `cv::imdecode()` → cv::Mat
4. Cache in `frame_cache_` (thread-safe)
5. Main thread fetches & displays

---

## 🔧 CẤU HÌNH & TÙY CHỈNH

### **Thay đổi Window Size**
File: `src/client/main.cpp`
```cpp
int initialWidth = 1280;   // Default: 1280x720
int initialHeight = 720;

// Options:
// 1920x1080 - Full HD
// 1600x900  - 16:9 ratio
// 1024x768  - 4:3 ratio
```

---

### **Thay đổi Scaling Algorithm**
File: `src/client/main.cpp`
```cpp
cv::resize(display_frame, scaled_frame, 
           cv::Size(scaledWidth, scaledHeight), 
           0, 0, cv::INTER_LINEAR);  // Current

// Options:
// cv::INTER_LINEAR  - Bilinear (balanced)
// cv::INTER_CUBIC   - Bicubic (smoother, slower)
// cv::INTER_NEAREST - Fast, pixelated
// cv::INTER_LANCZOS4 - Best quality, slowest
```

---

### **Disable Coordinate Scaling**
File: `src/client/InputHandler.cpp` → `onMouse()`
```cpp
// Current (with scaling):
int remoteX = (int)(x / displayScale);
int remoteY = (int)(y / displayScale);

// Direct mapping (no scaling):
int remoteX = x;
int remoteY = y;
```

---

### **Custom Key Mappings**
File: `src/client/InputHandler.cpp` → `convertKeyToVirtualKeyCode()`

Thêm mappings tùy chỉnh:
```cpp
switch (cvKey) {
    case '~': return VK_OEM_3;  // Backtick/tilde
    case '+': return VK_OEM_PLUS;
    // Thêm các phím khác...
}
```

---

## 📦 CẤU TRÚC FILE

```
client/
├── README.md                    # File này
│
├── main.cpp                     # Entry point
│   ├─► Main thread: UI loop
│   │   ├─► Create OpenCV window
│   │   ├─► getLatestFrame() & display
│   │   ├─► Keyboard capture
│   │   └─► ESC to exit
│   │
│   └─► IO thread: ioc.run()
│
├── Client.cpp/hpp               # TCP Client & Stream Receiver
│   ├─► connect(): Establish connection
│   ├─► do_read_header/body(): Receive loop
│   ├─► getLatestFrame(): Thread-safe fetch
│   ├─► sendControlEvent(): Queue JSON
│   └─► do_write_control_message(): Send loop
│
└── InputHandler.cpp/hpp         # Input Capture
    ├─► install(): Register mouse callback
    ├─► onMouse(): Mouse event handler
    │   ├─► Coordinate transformation
    │   └─► Generate JSON events
    ├─► convertKeyToVirtualKeyCode(): Key mapper
    │   ├─► OpenCV codes → VK codes
    │   └─► Handle special keys
    └─► setDisplayScale(): Update scale factor
```

## 💡 SỬ DỤNG TIPS

### **Improve Performance:**
- ✅ Resize window smaller → Less scaling overhead
- ✅ Use wired connection (not WiFi)
- ✅ Close bandwidth-heavy apps

### **Better Image Quality:**
- ✅ Increase JPEG quality on server (80 → 90)
- ✅ Use `INTER_CUBIC` scaling

### **Troubleshooting:**
- ✅ Check server logs first
- ✅ Use Wireshark to debug protocol
- ✅ Test on localhost before LAN

---

## 📝 GHI CHÚ

- **Đảm bảo Server đã chạy** trước khi khởi động Client
- **Mặc định kết nối**: `localhost:12345`
- **Window mode**: Resizable (keep aspect ratio)
- **Exit**: ESC key hoặc close window
- **Thread-safe**: Frame cache protected by mutex
- **Platform**: Windows only (OpenCV + Win32 message pump)


**Developed by Nhóm 01 - Lập trình mạng**