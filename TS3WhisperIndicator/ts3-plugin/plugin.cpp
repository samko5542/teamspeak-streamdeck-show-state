#include "plugin.h"

#ifndef _WIN32
#error "TS3 Whisper Indicator is Windows-only."
#endif

#define NOMINMAX
#include <Windows.h>

#include "plugin_definitions.h"
#include "teamspeak/public_errors.h"
#include "websocket_server.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>

namespace {

constexpr int PLUGIN_API_VERSION = 26;
constexpr unsigned short WEBSOCKET_PORT = 8765;

TS3Functions ts3Functions{};
std::mutex stateMutex;
std::string currentState = "idle";
std::unique_ptr<ts3whisper::WebSocketServer> server;

std::string jsonForState(const std::string& state)
{
    return std::string("{\"state\":\"") + state + "\"}";
}

void publishState(const std::string& state)
{
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (currentState != state) {
            currentState = state;
            changed = true;
        }
    }

    if (changed && server && server->isRunning()) {
        server->broadcast(jsonForState(state));
    }
}

bool isOwnClient(uint64 serverConnectionHandlerID, anyID clientID)
{
    if (!ts3Functions.getClientID) {
        return false;
    }

    anyID ownClientID = 0;
    if (ts3Functions.getClientID(serverConnectionHandlerID, &ownClientID) != ERROR_ok) {
        return false;
    }

    return ownClientID == clientID;
}

int wideToUtf8(const wchar_t* source, char* destination, int destinationSize)
{
    return WideCharToMultiByte(CP_UTF8, 0, source, -1, destination, destinationSize, nullptr, nullptr);
}

} // namespace

const char* ts3plugin_name()
{
    static char name[128]{};
    if (name[0] == '\0') {
        if (wideToUtf8(L"TS3 Whisper Indicator", name, static_cast<int>(sizeof(name))) == 0) {
            std::strcpy(name, "TS3 Whisper Indicator");
        }
    }
    return name;
}

const char* ts3plugin_version()
{
    return "1.0.0";
}

int ts3plugin_apiVersion()
{
    return PLUGIN_API_VERSION;
}

const char* ts3plugin_author()
{
    return "TS3 Whisper Indicator Project";
}

const char* ts3plugin_description()
{
    return "Publishes the local TeamSpeak 3 talk/whisper state to localhost WebSocket clients on port 8765.";
}

void ts3plugin_setFunctionPointers(const struct TS3Functions funcs)
{
    ts3Functions = funcs;
}

int ts3plugin_init()
{
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        currentState = "idle";
    }

    server = std::make_unique<ts3whisper::WebSocketServer>(WEBSOCKET_PORT);
    if (!server->start()) {
        if (ts3Functions.logMessage) {
            ts3Functions.logMessage("TS3 Whisper Indicator failed to start localhost WebSocket server on 127.0.0.1:8765", LogLevel_ERROR, "TS3WhisperIndicator", 0);
        }
        server.reset();
        return 1;
    }

    server->broadcast(jsonForState("idle"));

    if (ts3Functions.logMessage) {
        ts3Functions.logMessage("TS3 Whisper Indicator WebSocket server listening on 127.0.0.1:8765", LogLevel_INFO, "TS3WhisperIndicator", 0);
    }

    return 0;
}

void ts3plugin_shutdown()
{
    if (server) {
        server->broadcast(jsonForState("idle"));
        server->stop();
        server.reset();
    }
}

int ts3plugin_offersConfigure()
{
    return PLUGIN_OFFERS_NO_CONFIGURE;
}

void ts3plugin_onTalkStatusChangeEvent(uint64 serverConnectionHandlerID, int status, int isReceivedWhisper, anyID clientID)
{
    if (!isOwnClient(serverConnectionHandlerID, clientID)) {
        return;
    }

    if (status == STATUS_TALKING || status == STATUS_TALKING_WHILE_DISABLED) {
        publishState(isReceivedWhisper != 0 ? "whisper" : "talk");
        return;
    }

    publishState("idle");
}

void ts3plugin_onConnectStatusChangeEvent(uint64 serverConnectionHandlerID, int newStatus, unsigned int errorNumber)
{
    (void)serverConnectionHandlerID;
    (void)errorNumber;

    if (newStatus == STATUS_DISCONNECTED) {
        publishState("idle");
    }
}
