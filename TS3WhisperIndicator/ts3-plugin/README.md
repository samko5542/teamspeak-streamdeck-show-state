# TeamSpeak 3 Client Plugin

This directory contains the Windows x64 TeamSpeak 3 client plugin for TS3 Whisper Indicator.

The plugin is based on the TeamSpeak 3 Client Plugin SDK example plugin pattern: it exports the required `ts3plugin_*` entry points, receives the `TS3Functions` callback table from TeamSpeak, and handles TeamSpeak callbacks directly.

## What it does

- Starts a lightweight WebSocket server bound to `127.0.0.1:8765` when TeamSpeak loads the plugin.
- Uses `ts3plugin_onTalkStatusChangeEvent(uint64 serverConnectionHandlerID, int status, int isReceivedWhisper, anyID clientID)` to detect talk state changes.
- Filters talk status events to the local client by calling `TS3Functions::getClientID`.
- Broadcasts one JSON message to all connected localhost WebSocket clients whenever state changes:
  - `{"state":"idle"}`
  - `{"state":"talk"}`
  - `{"state":"whisper"}`
- Stops the WebSocket server cleanly when TeamSpeak unloads the plugin.

## Requirements

- Windows 10 or newer, x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.24 or newer
- vcpkg
- TeamSpeak 3 Client Plugin SDK API 26 headers

## Dependencies

Install WebSocket dependencies with vcpkg:

```powershell
vcpkg install websocketpp:x64-windows asio:x64-windows
```

## Build

From this directory:

```powershell
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk
cmake --build build --config Release
```

Replace `C:/vcpkg` and `C:/dev/ts3client-pluginsdk` with your actual paths.

The built plugin DLL is:

```text
build/bin/Release/ts3_whisper_indicator_win64.dll
```

## Install in TeamSpeak 3

1. Close TeamSpeak 3.
2. Copy the DLL to the TeamSpeak 3 client plugins directory:

   ```text
   %APPDATA%\TS3Client\plugins\ts3_whisper_indicator_win64.dll
   ```

   Create the `plugins` directory if it does not exist.
3. Start TeamSpeak 3.
4. Open **Tools > Options > Addons > Plugins**.
5. Enable **TS3 Whisper Indicator**.
6. Restart TeamSpeak if TeamSpeak asks you to reload plugins.

## Notes

- The plugin is Windows-only and intentionally fails CMake configuration on non-Windows or non-x64 builds.
- The WebSocket server binds only to loopback (`127.0.0.1`), not to external network interfaces.
- If TeamSpeak reloads plugins, Stream Deck clients will disconnect and reconnect to the new server instance automatically.
