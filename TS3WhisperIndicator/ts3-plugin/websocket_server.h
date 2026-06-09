#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace ts3whisper {

class WebSocketServer {
public:
    explicit WebSocketServer(std::uint16_t port = 8765);
    ~WebSocketServer();

    WebSocketServer(const WebSocketServer&) = delete;
    WebSocketServer& operator=(const WebSocketServer&) = delete;

    bool start();
    void stop();
    void broadcast(const std::string& message);
    bool isRunning() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace ts3whisper
