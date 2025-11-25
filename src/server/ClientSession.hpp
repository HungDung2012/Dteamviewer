#pragma once

// Fix for MSVC Boost.Asio source location issue
#ifndef BOOST_ASIO_DISABLE_SOURCE_LOCATION
#define BOOST_ASIO_DISABLE_SOURCE_LOCATION
#endif

#include <boost/asio.hpp>
#include <memory>
#include <opencv2/opencv.hpp>
#include "ScreenCapturer.hpp"
#include "InputSimulator.hpp"
#include "common/Protocol.hpp"

namespace net = boost::asio;
using tcp = net::ip::tcp;

class ClientSession : public std::enable_shared_from_this<ClientSession> {
public:
    ClientSession(tcp::socket socket, net::io_context& ioc);
    ~ClientSession();
    void start(); // Bắt đầu session

private:
    // Bắt đầu 2 vòng lặp (loop) bất đồng bộ
    void start_streaming(); // Gửi ảnh màn hình
    void start_listening(); // Nhận lệnh điều khiển

    // Vòng lặp nhận lệnh
    void do_read_header();
    void do_read_body(MessageHeader header);

    // Vòng lặp gửi stream
    void do_capture_and_send();
    void on_frame_sent(const boost::system::error_code& ec, std::size_t length);

    tcp::socket socket_;
    net::strand<net::io_context::executor_type> strand_; // Đảm bảo thread-safety
    ScreenCapturer capturer_;
    InputSimulator simulator_;

    // Buffers (để tránh cấp phát lại liên tục)
    MessageHeader read_header_buffer_;
    std::vector<char> read_body_buffer_;
    std::vector<uchar> send_frame_buffer_; // Buffer cho ảnh JPEG đã nén
    MessageHeader send_frame_header_;
    std::array<net::const_buffer, 2> send_buffers_; // Gửi header và body trong 1 lần

    std::vector<int> jpeg_params_;
    cv::Mat frame_cache_; // Cache cho frame ảnh
};