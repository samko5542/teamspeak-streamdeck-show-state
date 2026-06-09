#include "websocket_server.h"

#ifndef _WIN32
#error "TS3 Whisper Indicator is Windows-only."
#endif

#define ASIO_STANDALONE
#define _WEBSOCKETPP_CPP11_STL_
#define NOMINMAX
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <atomic>
#include <chrono>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

namespace ts3whisper {

namespace {
using Server = websocketpp::server<websocketpp::config::asio>;
using ConnectionHandle = websocketpp::connection_hdl;

struct ConnectionHandleLess {
    bool operator()(const ConnectionHandle& lhs, const ConnectionHandle& rhs) const
    {
        return std::owner_less<ConnectionHandle>()(lhs, rhs);
    }
};
} // namespace

struct WebSocketServer::Impl {
    explicit Impl(std::uint16_t serverPort)
        : port(serverPort)
    {
    }

    std::uint16_t port;
    Server server;
    std::thread thread;
    mutable std::mutex mutex;
    std::set<ConnectionHandle, ConnectionHandleLess> clients;
    std::string lastMessage = "{\"state\":\"idle\"}";
    std::atomic_bool running{false};
    std::atomic_bool stopRequested{false};
};

WebSocketServer::WebSocketServer(std::uint16_t port)
    : impl_(std::make_unique<Impl>(port))
{
}

WebSocketServer::~WebSocketServer()
{
    stop();
}

bool WebSocketServer::start()
{
    if (impl_->running.exchange(true)) {
        return true;
    }

    impl_->stopRequested = false;

    try {
        impl_->server.clear_access_channels(websocketpp::log::alevel::all);
        impl_->server.clear_error_channels(websocketpp::log::elevel::all);
        impl_->server.init_asio();
        impl_->server.set_reuse_addr(true);

        impl_->server.set_open_handler([this](const ConnectionHandle& handle) {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            impl_->clients.insert(handle);
            const std::string message = impl_->lastMessage;
            try {
                impl_->server.send(handle, message, websocketpp::frame::opcode::text);
            } catch (...) {
            }
        });

        impl_->server.set_close_handler([this](const ConnectionHandle& handle) {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            impl_->clients.erase(handle);
        });

        impl_->server.set_fail_handler([this](const ConnectionHandle& handle) {
            std::lock_guard<std::mutex> lock(impl_->mutex);
            impl_->clients.erase(handle);
        });

        websocketpp::lib::asio::ip::address address = websocketpp::lib::asio::ip::address::from_string("127.0.0.1");
        impl_->server.listen(address, impl_->port);
        impl_->server.start_accept();

        impl_->thread = std::thread([this]() {
            try {
                impl_->server.run();
            } catch (...) {
                // Keep exceptions inside the worker thread so TeamSpeak can unload the plugin safely.
            }
            impl_->running = false;
        });
    } catch (...) {
        impl_->running = false;
        return false;
    }

    return true;
}

void WebSocketServer::stop()
{
    if (!impl_->running.exchange(false)) {
        if (impl_->thread.joinable()) {
            impl_->thread.join();
        }
        return;
    }

    impl_->stopRequested = true;

    try {
        impl_->server.stop_listening();
    } catch (...) {
    }

    std::set<ConnectionHandle, ConnectionHandleLess> clients;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        clients = impl_->clients;
        impl_->clients.clear();
    }

    for (const auto& client : clients) {
        try {
            impl_->server.close(client, websocketpp::close::status::going_away, "TeamSpeak plugin unloaded");
        } catch (...) {
        }
    }

    try {
        impl_->server.stop();
    } catch (...) {
    }

    if (impl_->thread.joinable()) {
        impl_->thread.join();
    }
}

void WebSocketServer::broadcast(const std::string& message)
{
    std::set<ConnectionHandle, ConnectionHandleLess> clients;
    {
        std::lock_guard<std::mutex> lock(impl_->mutex);
        impl_->lastMessage = message;
        if (!impl_->running) {
            return;
        }
        clients = impl_->clients;
    }

    for (const auto& client : clients) {
        try {
            impl_->server.send(client, message, websocketpp::frame::opcode::text);
        } catch (...) {
        }
    }
}

bool WebSocketServer::isRunning() const
{
    return impl_->running;
}

} // namespace ts3whisper
