#include "Server.hpp"
#include "ClientSession.hpp"
#include <iostream>

Server::Server(net::io_context& ioc, std::uint16_t port)
    : ioc_(ioc),
    acceptor_(ioc, tcp::endpoint(tcp::v4(), port))
{
    std::cout << "   TeamView Server\n";
    std::cout << "Starting on port " << port << "...\n" << std::endl;

    std::cout << "Server is ready and listening for connections..." << std::endl;
    std::cout << "Waiting for clients to connect...\n" << std::endl;

    // Bắt đầu lắng nghe kết nối
    do_accept();
}

void Server::do_accept() {
    acceptor_.async_accept(
        [this](const boost::system::error_code& ec, tcp::socket socket) {
            if (!ec) {
                std::cout << "New client connected from: " 
                          << socket.remote_endpoint().address().to_string() 
                          << ":" << socket.remote_endpoint().port() << std::endl;
                std::cout << std::endl;
                // Tạo một session mới cho client này
                std::make_shared<ClientSession>(std::move(socket), ioc_)->start();

            }
            else {
                std::cerr << "Accept error: " << ec.message() << std::endl;
            }

            // Tiếp tục lắng nghe kết nối mới
            do_accept();
        });
}