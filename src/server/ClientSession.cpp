#include "ClientSession.hpp"
#include <iostream>

ClientSession::ClientSession(tcp::socket socket, net::io_context& ioc)
    : socket_(std::move(socket)),
    strand_(net::make_strand(ioc)) {

    // Cấu hình nén JPEG, 80% chất lượng
    jpeg_params_.push_back(cv::IMWRITE_JPEG_QUALITY);
    jpeg_params_.push_back(80);
}

ClientSession::~ClientSession() {
    std::cout << "Client session ended." << std::endl;
}

void ClientSession::start() {
    std::cout << "Client session started, beginning screen stream..." << std::endl;
    // Bắt đầu cả 2 vòng lặp: gửi và nhận
    start_streaming();
    start_listening();
}

//--- Vòng lặp nhận lệnh (Listening Loop) ---

void ClientSession::start_listening() {
    do_read_header();
}

void ClientSession::do_read_header() {
    auto self = shared_from_this();
    net::async_read(socket_,
        net::buffer(&read_header_buffer_, sizeof(MessageHeader)),
        net::bind_executor(strand_, [self](const boost::system::error_code& ec, std::size_t length) {
            if (!ec) {
                // Đã nhận header, kiểm tra xem có hợp lệ không
                if (self->read_header_buffer_.type == MsgType::Control && self->read_header_buffer_.size > 0) {
                    self->do_read_body(self->read_header_buffer_);
                }
                else {
                    std::cerr << "Invalid header received." << std::endl;
                }
            }
            else {
                std::cerr << "Read header error: " << ec.message() << std::endl;
                // (Client ngắt kết nối)
            }
            }));
}

void ClientSession::do_read_body(MessageHeader header) {
    auto self = shared_from_this();
    read_body_buffer_.resize(header.size); // Đảm bảo buffer đủ lớn

    net::async_read(socket_,
        net::buffer(read_body_buffer_.data(), header.size),
        net::bind_executor(strand_, [self, header](const boost::system::error_code& ec, std::size_t length) {
            if (!ec) {
                try {
                    // Chuyển buffer char sang string và parse JSON
                    std::string json_str(self->read_body_buffer_.data(), header.size);
                    json event = json::parse(json_str);

                    // Gửi sự kiện đến InputSimulator
                    self->simulator_.handleEvent(event);

                }
                catch (std::exception& e) {
                    std::cerr << "JSON parse error: " << e.what() << std::endl;
                }

                // Lắng nghe tin nhắn tiếp theo
                self->do_read_header();
            }
            else {
                std::cerr << "Read body error: " << ec.message() << std::endl;
            }
            }));
}


void ClientSession::start_streaming() {
    std::cout << "Starting screen capture loop..." << std::endl;
    do_capture_and_send();
}

void ClientSession::do_capture_and_send() {
    auto self = shared_from_this();

    // 1. Chụp ảnh màn hình
    if (!capturer_.capture(frame_cache_)) {
        std::cerr << "Screen capture failed!" << std::endl;
        // Thử lại sau một lát
        net::steady_timer timer(socket_.get_executor());
        timer.expires_after(std::chrono::milliseconds(4)); // 250 FPS
        timer.async_wait(net::bind_executor(strand_, [self](auto...) {
            self->do_capture_and_send();
            }));
        return;
    }

    // Debug: Log khi capture thành công
    static bool first_capture = true;
    if (first_capture) {
        std::cout << "First screen capture successful! Size: " 
                  << frame_cache_.cols << "x" << frame_cache_.rows << std::endl;
        first_capture = false;
    }

    // 2. Nén ảnh thành JPEG vào buffer
    if (!cv::imencode(".jpg", frame_cache_, send_frame_buffer_, jpeg_params_)) {
        std::cerr << "JPEG encoding failed!" << std::endl;
        // Thử lại
        net::post(strand_, [self]() {
            self->do_capture_and_send();
        });
        return;
    }

    // Debug: Log khi encode thành công
    static bool first_encode = true;
    if (first_encode) {
        std::cout << "First JPEG encode successful! Size: " 
                  << send_frame_buffer_.size() << " bytes" << std::endl;
        first_encode = false;
    }

    // 3. Chuẩn bị header và buffer
    send_frame_header_.type = MsgType::Screen;
    send_frame_header_.size = static_cast<std::uint32_t>(send_frame_buffer_.size());

    // Debug: Log khi gửi frame đầu tiên
    static bool first_send = true;
    if (first_send) {
        std::cout << "Sending first frame to client... (Header size: " 
                  << sizeof(MessageHeader) << " bytes, Frame: " 
                  << send_frame_header_.size << " bytes)" << std::endl;
        first_send = false;
    }

    // Chúng ta sẽ gửi header và body ảnh trong một thao tác write
    send_buffers_[0] = net::buffer(&send_frame_header_, sizeof(MessageHeader));
    send_buffers_[1] = net::buffer(send_frame_buffer_.data(), send_frame_buffer_.size());

    // 4. Gửi bất đồng bộ
    net::async_write(socket_, send_buffers_,
        net::bind_executor(strand_, [self](const boost::system::error_code& ec, std::size_t length) {
            self->on_frame_sent(ec, length);
            }));
}

void ClientSession::on_frame_sent(const boost::system::error_code& ec, std::size_t length) {
    if (!ec) {
        // Log frame đầu tiên được gửi
        static bool first_sent = true;
        if (first_sent) {
            std::cout << "First frame sent successfully! (" << length << " bytes total)" << std::endl;
            first_sent = false;
        }
        
        // Gửi thành công, tiếp tục chụp và gửi frame tiếp theo
        // Điều chỉnh FPS delay tùy theo nhu cầu:
        // - 16ms ≈ 60 FPS (mượt nhất, tốn băng thông)
        // - 33ms ≈ 30 FPS (cân bằng)
        // - 50ms ≈ 20 FPS (tiết kiệm băng thông)
        auto self = shared_from_this();
        net::steady_timer timer(socket_.get_executor());
        timer.expires_after(std::chrono::milliseconds(8)); // 125 FPS
        timer.async_wait(net::bind_executor(strand_, [self](auto...) {
            self->do_capture_and_send();
        }));
    }
    else {
        std::cerr << "Write frame error: " << ec.message() << std::endl;
        // (Client ngắt kết nối)
    }
}