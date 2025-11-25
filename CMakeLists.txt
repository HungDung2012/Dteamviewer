cmake_minimum_required(VERSION 3.15)
project(SimpleRemoteDesktop CXX)

# --- Compiler definitions ---
# Fix Boost.Asio source location issue with MSVC
add_definitions(-DBOOST_ASIO_DISABLE_SOURCE_LOCATION)

# --- Tìm các thư viện ---

# 1. OpenCV
find_package(OpenCV REQUIRED COMPONENTS core highgui imgcodecs)
# core (cho Mat), highgui (cho imshow, imencode), imgcodecs (cho nén/giải nén)

# 2. Boost
# Đảm bảo bạn đã cài đặt Boost (bao gồm cả Asio và SSL)
find_package(Boost 1.71.0 REQUIRED COMPONENTS system asio)
# system là cần thiết cho Asio

# 3. OpenSSL
find_package(OpenSSL REQUIRED)

# 4. nlohmann-json (header-only, chỉ cần include thư mục)
# Chúng ta giả định nó nằm trong vendor/
include_directories(vendor)

# --- Bao gồm thư mục include chung ---
include_directories(include)

# --- Định nghĩa thư viện chung (common) ---
add_library(common
    src/common/Protocol.cpp
    src/common/SecureSocket.cpp
)
target_include_directories(common PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(common
    PUBLIC
        Boost::boost
        Boost::system
        Boost::asio
        OpenSSL::SSL
        OpenSSL::Crypto
)

# --- Định nghĩa Server (Executable) ---
add_executable(server
    src/server/main.cpp
    src/server/Server.cpp
    src/server/ClientSession.cpp
    src/server/ScreenCapturer.cpp
    src/server/InputSimulator.cpp
)
target_link_libraries(server
    PRIVATE
        common
        ${OpenCV_LIBS}
)

# --- Định nghĩa Client (Executable) ---
add_executable(client
    src/client/main.cpp
    src/client/Client.cpp
    src/client/InputHandler.cpp

)
target_link_libraries(client
    PRIVATE
        common
        ${OpenCV_LIBS}
)