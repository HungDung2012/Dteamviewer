# MODULE SERVER

> 📘 **Server Component** - Máy bị điều khiển từ xa (Remote Desktop Host)

Server là thành phần chạy trên máy cần được điều khiển từ xa. Server thực hiện việc chụp màn hình liên tục, nén và gửi stream video đến Client, đồng thời nhận lệnh điều khiển từ Client để mô phỏng các thao tác chuột/phím trên máy local.

---

## 🎯 MỤC TIÊU 

Server chịu trách nhiệm:
- Tiếp nhận yêu cầu từ client
- Xử lý dữ liệu/tính toán
- Trả kết quả cho client

---

## ⚙️ CÔNG NGHỆ SỬ DỤNG

| Thành phần | Công nghệ |
|------------|-----------|
| **Ngôn ngữ** | C++17 |
| **Networking** | Boost.Asio |
| **Image Processing** | OpenCV 4.x |
| **Data Format** | nlohmann-json |


---

## � LUỒNG HOẠT ĐỘNG

### **1. Server Startup**
```cpp
Server(io_context, port=12345)
  └─► Create TCP acceptor
  └─► Bind to 0.0.0.0:12345
  └─► Start async_accept() loop
```

### **2. Client Connection**
```cpp
async_accept() callback
  └─► New socket received
  └─► Create ClientSession(socket)
  └─► session->start()
      ├─► start_streaming()  // Loop A
      └─► start_listening()  // Loop B
```

### **3. Streaming Loop (Loop A)**
```

server chụp màn hình, sau đó nén JPEG thành dạng JPEG data.
Sau đó, tạo header [type][size]. Rồi gửi [Header + JPEG data] qua TCP

do_capture_and_send():
  ┌────────────────────────────┐
  │ 1. capturer_.capture()     │ ──► GDI BitBlt màn hình
  │    └─► cv::Mat frame       │
  ├────────────────────────────┤
  │ 2. cv::imencode(".jpg")    │ ──► Nén JPEG 80%
  │    └─► vector<uchar> data  │
  ├────────────────────────────┤
  │ 3. Prepare header          │ ──► MsgType::Screen, size
  ├────────────────────────────┤
  │ 4. async_write()           │ ──► Gửi [header][jpeg_data]
  │    └─► on_frame_sent()     │
  └────────────────────────────┘
       │
       └─► Delay 8ms ──┐
                       │
       ┌───────────────┘
       └─► Repeat (125 FPS)
```

### **4. Control Loop (Loop B)**
```
do_read_header():
  ┌────────────────────────────┐
  │ 1. async_read() 5 bytes    │ ──► MessageHeader
  │    [type: 1][size: 4]      │
  ├────────────────────────────┤
  │ 2. Check type == Control   │
  └────────────────────────────┘
       │
       ▼
do_read_body(header.size):
  ┌────────────────────────────┐
  │ 3. async_read() body       │ ──► JSON string
  ├────────────────────────────┤
  │ 4. json::parse()           │ ──► Event object
  ├────────────────────────────┤
  │ 5. simulator_.handleEvent()│ ──► Call SendInput()
  └────────────────────────────┘
       │
       └─► do_read_header() (Repeat)
```


---

## 📦 CẤU TRÚC

```
server/
├── README.md                    # File này
│
├── main.cpp                     # Entry point
│   ├─► Create io_context
│   ├─► Create Server(ioc, port)
│   └─► Run on thread pool
│
├── Server.cpp/hpp               # TCP Acceptor
│   ├─► Constructor: Bind & Listen
│   ├─► do_accept(): Accept loop
│   └─► Create ClientSession per client
│
├── ClientSession.cpp/hpp        # Per-client handler
│   ├─► start(): Init dual loops
│   ├─► start_streaming(): Screen loop
│   ├─► start_listening(): Control loop
│   ├─► do_capture_and_send(): Capture → Encode → Send
│   ├─► do_read_header(): Read message header
│   └─► do_read_body(): Read & process JSON
│
├── ScreenCapturer.cpp/hpp       # Windows GDI Capture
│   ├─► Constructor: Init DC & Bitmap
│   ├─► capture(cv::Mat&): BitBlt → GetDIBits
│   └─► Destructor: Cleanup GDI resources
│
└── InputSimulator.cpp/hpp       # SendInput Wrapper
    ├─► handleEvent(json): Parse & dispatch
    ├─► simulateMouseMove(x, y)
    ├─► simulateMouseClick(button, down)
    ├─► simulateKeyPress(vk, down)
    └─► simulateMouseWheel(delta)
```

**Developed by Nhóm 01 - Lập trình mạng**
