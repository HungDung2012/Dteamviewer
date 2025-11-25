#pragma once

// Fix for MSVC Boost.Asio source location issue
#ifndef BOOST_ASIO_DISABLE_SOURCE_LOCATION
#define BOOST_ASIO_DISABLE_SOURCE_LOCATION
#endif

#include <boost/asio.hpp>

namespace net = boost::asio;
using tcp = net::ip::tcp;

class Server {
public:
    Server(net::io_context& ioc, std::uint16_t port);

private:
    void do_accept();

    net::io_context& ioc_;
    tcp::acceptor acceptor_;
};