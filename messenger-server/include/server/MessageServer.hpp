#pragma once

#include <asio.hpp>
#include <memory>

namespace com::message::server {

class MessageServer {
private:
    asio::io_context& ioContext_;
    asio::ip::tcp::acceptor acceptor_;

public:
    MessageServer(asio::io_context& ioContext, int port);
    
    void start();

private:
    void doAccept();
};

} // namespace com::message::server
