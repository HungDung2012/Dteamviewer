#include "Client.hpp"
#include <iostream>

Client::Client(net::io_context& ioc)
    : socket_(ioc),
    strand_(net::make_strand(ioc)),
    has_new_frame_(false)
{
    // Tạo cửa sổ OpenCV (sẽ được tạo ở main thread)
    // cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);
}

// Thread-safe function để lấy frame mới nhất
bool Client::getLatestFrame(cv::Mat& output) {
    if (!has_new_frame_.load()) {
        return false; // Không có frame mới
    }
    
    std::lock_guard<std::mutex> lock(frame_mutex_);
    if (frame_cache_.empty()) {
        return false;
    }
    
    frame_cache_.copyTo(output);
    has_new_frame_.store(false); // Đánh dấu đã lấy frame
    return true;
}

void Client::connect(const std::string& host, std::uint16_t port) {
    std::cout << "   TeamView Client\n";
    std::cout << "Connecting to " << host << ":" << port << "...\n" << std::endl;

    tcp::resolver resolver(socket_.get_executor());
    auto endpoints = resolver.resolve(host, std::to_string(port));

    auto self = shared_from_this();
    net::async_connect(socket_, endpoints,
        [self, host, port](const boost::system::error_code& ec, const tcp::endpoint&) {
            if (!ec) {
                std::cout << "Connected to server successfully!\n" << std::endl;

                // Bắt đầu vòng lặp đọc
                self->do_read_header();
            }
            else {
                std::cerr << "CONNECTION FAILED\n";
            }
        });
}

//--- Vòng lặp nhận Stream ---

void Client::do_read_header() {
    auto self = shared_from_this();
    net::async_read(socket_,
        net::buffer(&read_header_buffer_, sizeof(MessageHeader)),
        net::bind_executor(strand_, [self](const boost::system::error_code& ec, std::size_t length) {
            if (!ec) {
                // Debug: Log header đầu tiên
                static bool first_header = true;
                if (first_header) {
                    std::cout << "First header received! Type: " 
                              << (int)self->read_header_buffer_.type 
                              << ", Size: " << self->read_header_buffer_.size 
                              << " bytes" << std::endl;
                    first_header = false;
                }
                
                if (self->read_header_buffer_.type == MsgType::Screen && self->read_header_buffer_.size > 0) {
                    self->do_read_body(self->read_header_buffer_);
                }
                else {
                    std::cerr << "Invalid header received. Type: " 
                              << (int)self->read_header_buffer_.type 
                              << ", Size: " << self->read_header_buffer_.size << std::endl;
                    // Vẫn tiếp tục đọc header tiếp theo
                    self->do_read_header();
                }
            }
            else {
                std::cerr << "Read header error: " << ec.message() << std::endl;
                self->input_handler_.uninstall(); // Ngắt kết nối, gỡ hooks
            }
            }));
}

void Client::do_read_body(MessageHeader header) {
    auto self = shared_from_this();
    read_body_buffer_.resize(header.size);

    // Debug: Log body đầu tiên
    static bool first_body = true;
    if (first_body) {
        std::cout << "Reading first frame body (" << header.size << " bytes)..." << std::endl;
        first_body = false;
    }

    net::async_read(socket_,
        net::buffer(read_body_buffer_.data(), header.size),
        net::bind_executor(strand_, [self, header](const boost::system::error_code& ec, std::size_t length) {
            if (!ec) {
                try {
                    // Giải nén buffer JPEG
                    cv::Mat decoded_frame = cv::imdecode(self->read_body_buffer_, cv::IMREAD_COLOR);

                    if (!decoded_frame.empty()) {
                        // Log lần đầu nhận được frame
                        static bool first_frame = true;
                        if (first_frame) {
                            std::cout << "First frame decoded successfully! Screen size: " 
                                      << decoded_frame.cols << "x" 
                                      << decoded_frame.rows << std::endl;
                            std::cout << "Stream is now active!\n" << std::endl;
                            first_frame = false;
                        }
                        
                        // LƯU frame vào cache (thread-safe), KHÔNG gọi imshow() ở đây
                        {
                            std::lock_guard<std::mutex> lock(self->frame_mutex_);
                            self->frame_cache_ = decoded_frame.clone(); // Deep copy
                        }
                        self->has_new_frame_.store(true); // Đánh dấu có frame mới
                    }
                    else {
                        std::cerr << "Warning: Decoded frame is empty! (Received " 
                                  << length << " bytes)" << std::endl;
                    }

                }
                catch (std::exception& e) {
                    std::cerr << "Frame decode error: " << e.what() << std::endl;
                }

                // Đọc frame tiếp theo
                self->do_read_header();
            }
            else {
                std::cerr << "Read body error: " << ec.message() << std::endl;
                self->input_handler_.uninstall(); // Ngắt kết nối, gỡ hooks
            }
            }));
}


//--- Vòng lặp gửi Input ---

void Client::sendControlEvent(const json& event) {
    // Đẩy vào strand để đảm bảo thread-safety
    net::post(strand_, [this, event]() {
        // Thêm tin nhắn vào hàng đợi
        write_queue_.push_back(event.dump());

        // Nếu không đang trong quá trình gửi, bắt đầu gửi
        if (write_queue_.size() == 1) {
            do_write_control_message();
        }
        });
}

void Client::do_write_control_message() {
    if (write_queue_.empty()) {
        return; // Không có gì để gửi
    }

    // Lấy tin nhắn đầu tiên
    const std::string& msg = write_queue_.front();

    // Chuẩn bị header
    write_header_buffer_.type = MsgType::Control;
    write_header_buffer_.size = static_cast<std::uint32_t>(msg.size());

    // Chuẩn bị buffers
    write_buffers_[0] = net::buffer(&write_header_buffer_, sizeof(MessageHeader));
    write_buffers_[1] = net::buffer(msg.data(), msg.size());

    auto self = shared_from_this();
    net::async_write(socket_, write_buffers_,
        net::bind_executor(strand_, [self](const boost::system::error_code& ec, std::size_t length) {
            if (!ec) {
                // Gửi thành công, xóa tin nhắn khỏi hàng đợi
                self->write_queue_.pop_front();

                // Nếu còn tin nhắn, tiếp tục gửi
                if (!self->write_queue_.empty()) {
                    self->do_write_control_message();
                }
            }
            else {
                std::cerr << "Write control error: " << ec.message() << std::endl;
            }
            }));
}