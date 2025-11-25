// Fix for MSVC Boost.Asio source location issue
#ifndef BOOST_ASIO_DISABLE_SOURCE_LOCATION
#define BOOST_ASIO_DISABLE_SOURCE_LOCATION
#endif

#include <iostream>
#include <boost/asio.hpp>
#include <vector>
#include <thread>
#include "Server.hpp"
#include "common/Consts.hpp"

namespace net = boost::asio;

int main() {
    try {
        net::io_context ioc;

        // Tạo server
        Server s(ioc, DEFAULT_PORT);

        // Chạy io_context trên một nhóm thread (thread pool)
        // Càng nhiều thread, càng xử lý được nhiều client
        unsigned int num_threads = std::thread::hardware_concurrency();
        if (num_threads == 0) num_threads = 4; // Tối thiểu 4 thread

        std::vector<std::thread> threads;
        for (unsigned int i = 0; i < num_threads; ++i) {
            threads.emplace_back([&ioc]() {
                try {
                    ioc.run();
                }
                catch (std::exception& e) {
                    std::cerr << "Exception in thread: " << e.what() << std::endl;
                }
                });
        }

        std::cout << "Server running on " << num_threads << " threads." << std::endl;

        // Chờ tất cả các thread kết thúc
        for (auto& t : threads) {
            t.join();
        }

    }
    catch (std::exception& e) {
        std::cerr << "Exception in main: " << e.what() << std::endl;
    }

    return 0;
}