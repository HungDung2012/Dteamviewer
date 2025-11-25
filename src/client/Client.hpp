#pragma once

// Fix for MSVC Boost.Asio source location issue
#ifndef BOOST_ASIO_DISABLE_SOURCE_LOCATION
#define BOOST_ASIO_DISABLE_SOURCE_LOCATION
#endif

#include <boost/asio.hpp>
#include <memory>
#include <mutex>
#include <atomic>
#include <opencv2/opencv.hpp>
#include "common/Protocol.hpp"
#include "InputHandler.hpp"
#include "C:\Users\admin\source\repos\teamview\vendor\nlohmann\json.hpp"

namespace net = boost::asio;
using tcp = net::ip::tcp;
using json = nlohmann::json;

class Client : public std::enable_shared_from_this<Client> {
public:
    Client(net::io_context& ioc);

    // Bắt đầu kết nối
    void connect(const std::string& host, std::uint16_t port);

    // Gửi tin nhắn điều khiển (được gọi từ InputHandler)
    void sendControlEvent(const json& event);

    // Lấy frame mới nhất để hiển thị (thread-safe)
    bool getLatestFrame(cv::Mat& output);

    // Tên cửa sổ OpenCV
    const std::string WINDOW_NAME = "Remote Desktop Stream";

private:
    // Vòng lặp nhận stream
    void do_read_header();
    void do_read_body(MessageHeader header);

    // Vòng lặp gửi control
    void do_write_control_message();

    tcp::socket socket_;
    net::strand<net::io_context::executor_type> strand_; // Đảm bảo thread-safety
    InputHandler input_handler_;

    // Buffers nhận
    MessageHeader read_header_buffer_;
    std::vector<char> read_body_buffer_;
    
    // Frame cache với thread safety
    cv::Mat frame_cache_; 
    std::mutex frame_mutex_;
    std::atomic<bool> has_new_frame_{false};

    // Buffers gửi
    std::deque<std::string> write_queue_; // Hàng đợi tin nhắn JSON
    MessageHeader write_header_buffer_;
    std::array<net::const_buffer, 2> write_buffers_;
};