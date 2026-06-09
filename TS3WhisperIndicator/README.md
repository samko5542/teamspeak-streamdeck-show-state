# TS3 Whisper Indicator

TS3 Whisper Indicator is a complete Windows-only project that displays the local TeamSpeak 3 talking state on a Stream Deck key.

## Components

1. **TeamSpeak 3 client plugin (`ts3-plugin/`)**
   - C++17 DLL based on the TeamSpeak 3 Client Plugin SDK example plugin export/callback model.
   - Uses TeamSpeak talk status callbacks for local user talking state.
   - Uses the current TeamSpeak Plugin SDK callback parameter `isReceivedWhisper` to distinguish normal speech from whisper speech.
   - Hosts a lightweight localhost WebSocket server on `127.0.0.1:8765`.

2. **Stream Deck plugin (`streamdeck-plugin/`)**
   - JavaScript ES module using Stream Deck SDK 2 (`@elgato/streamdeck`).
   - Provides one action: **TS3 Talk Status**.
   - Connects to the TeamSpeak plugin WebSocket endpoint and updates the key image in real time.

## State protocol

The TeamSpeak plugin broadcasts JSON text frames over WebSocket:

```json
{"state":"idle"}
{"state":"talk"}
{"state":"whisper"}
```

The Stream Deck plugin maps those states to SVG icons:

| State | Icon |
| --- | --- |
| `idle` | black circle |
| `talk` | blue circle |
| `whisper` | red circle |

## Project structure

```text
TS3WhisperIndicator/
├── ts3-plugin/
│   ├── CMakeLists.txt
│   ├── plugin.cpp
│   ├── plugin.h
│   ├── websocket_server.cpp
│   ├── websocket_server.h
│   └── README.md
│
├── streamdeck-plugin/
│   ├── manifest.json
│   ├── package.json
│   ├── plugin.js
│   ├── images/
│   │   ├── idle.svg
│   │   ├── talk.svg
│   │   └── whisper.svg
│   └── README.md
│
└── README.md
```

## Installation guide

For complete clone/download/build/install instructions, including Windows, WSL, and native Linux notes, see [`install.md`](install.md).

## Full build and install instructions

### 1. Build and install the TeamSpeak plugin

Requirements:

- Windows 10 or newer, x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.24 or newer
- vcpkg
- TeamSpeak 3 Client Plugin SDK API 26 headers

Install dependencies:

```powershell
vcpkg install websocketpp:x64-windows asio:x64-windows
```

Build:

```powershell
cd TS3WhisperIndicator\ts3-plugin
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk
cmake --build build --config Release
```

Install:

1. Close TeamSpeak 3.
2. Copy:

   ```text
   TS3WhisperIndicator\ts3-plugin\build\bin\Release\ts3_whisper_indicator_win64.dll
   ```

   to:

   ```text
   %APPDATA%\TS3Client\plugins\ts3_whisper_indicator_win64.dll
   ```

3. Start TeamSpeak 3.
4. Open **Tools > Options > Addons > Plugins**.
5. Enable **TS3 Whisper Indicator**.

### 2. Build and install the Stream Deck plugin

Requirements:

- Windows 10 or newer
- Stream Deck 6.6 or newer
- npm

Build / validate:

```powershell
cd TS3WhisperIndicator\streamdeck-plugin
npm install
npm run build
```

Install:

1. Close Stream Deck.
2. Ensure production dependencies are installed:

   ```powershell
   npm install --omit=dev
   ```

3. Copy the `streamdeck-plugin` directory to:

   ```text
   %APPDATA%\Elgato\StreamDeck\Plugins\com.example.ts3whisperindicator.sdPlugin
   ```

4. Start Stream Deck.
5. Drag **TeamSpeak > TS3 Talk Status** onto a key.

## Operation

- Start TeamSpeak and enable the TeamSpeak plugin.
- Start Stream Deck with the Stream Deck plugin installed.
- When you are idle, the key is a black circle.
- When you talk normally, the key changes to a blue circle.
- When TeamSpeak reports the local talk status event as a received whisper via `isReceivedWhisper`, the key changes to a red circle.
- If TeamSpeak unloads or reloads the plugin, the Stream Deck plugin falls back to idle and reconnects every 2 seconds.
