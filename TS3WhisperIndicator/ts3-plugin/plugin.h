#pragma once

#include "teamspeak/public_definitions.h"
#include "ts3_functions.h"

#ifdef _WIN32
#define TS3_PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#error "TS3 Whisper Indicator is Windows-only."
#endif

TS3_PLUGIN_EXPORT const char* ts3plugin_name();
TS3_PLUGIN_EXPORT const char* ts3plugin_version();
TS3_PLUGIN_EXPORT int ts3plugin_apiVersion();
TS3_PLUGIN_EXPORT const char* ts3plugin_author();
TS3_PLUGIN_EXPORT const char* ts3plugin_description();
TS3_PLUGIN_EXPORT void ts3plugin_setFunctionPointers(const struct TS3Functions funcs);
TS3_PLUGIN_EXPORT int ts3plugin_init();
TS3_PLUGIN_EXPORT void ts3plugin_shutdown();
TS3_PLUGIN_EXPORT int ts3plugin_offersConfigure();
TS3_PLUGIN_EXPORT void ts3plugin_onTalkStatusChangeEvent(uint64 serverConnectionHandlerID, int status, int isReceivedWhisper, anyID clientID);
TS3_PLUGIN_EXPORT void ts3plugin_onConnectStatusChangeEvent(uint64 serverConnectionHandlerID, int newStatus, unsigned int errorNumber);
