# TS3 Whisper Indicator Installation and Build Guide

This guide explains how to clone the project, download the required SDKs/dependencies, build the TeamSpeak plugin and Stream Deck plugin, and install them.

> **Platform reality check:** the runtime project is **Windows x64 only**. The TeamSpeak 3 client plugin is a Windows DLL loaded by the Windows TeamSpeak 3 client, and the Stream Deck manifest is restricted to Windows. Native Linux can validate the JavaScript and inspect files, but it cannot produce or install a usable TeamSpeak plugin DLL for TeamSpeak on Windows. WSL can be used as a shell, but the actual C++ build must invoke the Windows Visual Studio/CMake/vcpkg toolchain.

## Repository layout

```text
TS3WhisperIndicator/
├── ts3-plugin/            # C++ TeamSpeak 3 client plugin DLL
├── streamdeck-plugin/     # Stream Deck SDK 2 plugin
└── install.md             # This guide
```

## Required downloads

### Required for the TeamSpeak plugin

1. **Visual Studio 2022**
   - Install the **Desktop development with C++** workload.
   - Include the Windows SDK and MSVC x64 build tools.

2. **CMake**
   - Install CMake 3.24 or newer.
   - Ensure `cmake.exe` is available on `PATH`.

3. **vcpkg**
   - Used for `websocketpp` and standalone `asio`.

4. **TeamSpeak 3 Client Plugin SDK**
   - Clone or download the TeamSpeak SDK repository:

     ```powershell
     git clone https://github.com/teamspeak/ts3client-pluginsdk.git C:\dev\ts3client-pluginsdk
     ```

   - The path passed to CMake as `TS3_PLUGIN_SDK_DIR` must contain the SDK `include` directory, for example:

     ```text
     C:\dev\ts3client-pluginsdk\include\teamspeak\public_definitions.h
     C:\dev\ts3client-pluginsdk\include\ts3_functions.h
     ```

### Required for the Stream Deck plugin

1. **Stream Deck application**
   - Install Stream Deck 6.6 or newer on Windows.

2. **Node.js / npm**
   - The plugin itself runs in the Stream Deck SDK 2 Node runtime.
   - Install Node.js 20 or newer for development commands such as `npm install` and `npm run build`.

3. **Stream Deck SDK package**
   - No separate SDK archive is required for this project.
   - The SDK dependency is installed by npm from `@elgato/streamdeck`.

4. **Optional Stream Deck CLI**
   - Useful for packaging/linking Stream Deck plugins:

     ```powershell
     npm install -g @elgato/cli@latest
     ```

## Clone this project

Replace `<repo-url>` with the URL of this repository.

### Windows PowerShell

```powershell
mkdir C:\dev
cd C:\dev
git clone <repo-url> teamspeak-streamdeck-show-state
cd teamspeak-streamdeck-show-state\TS3WhisperIndicator
```

### WSL shell

Use WSL for shell convenience, but keep the repo under `/mnt/c/...` if you want Windows tools to build and install files easily.

```bash
mkdir -p /mnt/c/dev
cd /mnt/c/dev
git clone <repo-url> teamspeak-streamdeck-show-state
cd teamspeak-streamdeck-show-state/TS3WhisperIndicator
```

### Native Linux shell

Native Linux can clone and validate the Stream Deck JavaScript, but it cannot build a usable Windows TeamSpeak plugin DLL without a Windows/MSVC toolchain.

```bash
mkdir -p ~/dev
cd ~/dev
git clone <repo-url> teamspeak-streamdeck-show-state
cd teamspeak-streamdeck-show-state/TS3WhisperIndicator
```

## Install vcpkg dependencies

### Windows PowerShell

```powershell
cd C:\dev
git clone https://github.com/microsoft/vcpkg.git C:\dev\vcpkg
C:\dev\vcpkg\bootstrap-vcpkg.bat
C:\dev\vcpkg\vcpkg.exe install websocketpp:x64-windows asio:x64-windows
```

The CMake toolchain file will be:

```text
C:\dev\vcpkg\scripts\buildsystems\vcpkg.cmake
```

### WSL shell invoking Windows vcpkg

If vcpkg is installed on the Windows side at `C:\dev\vcpkg`, call `vcpkg.exe` from WSL:

```bash
cd /mnt/c/dev
if [ ! -d vcpkg ]; then git clone https://github.com/microsoft/vcpkg.git vcpkg; fi
/mnt/c/dev/vcpkg/bootstrap-vcpkg.bat
/mnt/c/dev/vcpkg/vcpkg.exe install websocketpp:x64-windows asio:x64-windows
```

### Native Linux

Native Linux vcpkg dependencies are not enough to build the final TeamSpeak plugin because this project intentionally targets a Windows x64 DLL. Use native Linux only for non-runtime validation, or build on Windows/WSL with Windows tools.

## Build the TeamSpeak plugin on Windows

Open **x64 Native Tools Command Prompt for VS 2022** or a PowerShell session where Visual Studio build tools are available.

```powershell
cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\ts3-plugin
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk
cmake --build build --config Release
```

Expected output DLL:

```text
C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\ts3-plugin\build\bin\Release\ts3_whisper_indicator_win64.dll
```

## Build the TeamSpeak plugin from WSL using Windows tools

This does **not** build with Linux GCC/Clang. It calls Windows `cmake.exe` and Visual Studio from WSL.

```bash
cd /mnt/c/dev/teamspeak-streamdeck-show-state/TS3WhisperIndicator/ts3-plugin
cmake.exe -S . -B build -A x64 \
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk
cmake.exe --build build --config Release
```

Expected output DLL:

```text
C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\ts3-plugin\build\bin\Release\ts3_whisper_indicator_win64.dll
```

If `cmake.exe` cannot find Visual Studio from WSL, run the same commands in Windows PowerShell or in the **x64 Native Tools Command Prompt for VS 2022**.

## Native Linux TeamSpeak plugin build status

A native Linux build is intentionally unsupported.

```bash
cd ~/dev/teamspeak-streamdeck-show-state/TS3WhisperIndicator/ts3-plugin
cmake -S . -B build
```

Expected result:

```text
CMake error: TS3 Whisper Indicator supports Windows x64 only.
```

This is expected because TeamSpeak loads a Windows x64 DLL for this project.

## Install the TeamSpeak plugin

1. Close TeamSpeak 3.
2. Create the TeamSpeak plugins directory if needed:

   ```powershell
   New-Item -ItemType Directory -Force "$env:APPDATA\TS3Client\plugins"
   ```

3. Copy the built DLL:

   ```powershell
   Copy-Item `
     "C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\ts3-plugin\build\bin\Release\ts3_whisper_indicator_win64.dll" `
     "$env:APPDATA\TS3Client\plugins\ts3_whisper_indicator_win64.dll" `
     -Force
   ```

4. Start TeamSpeak 3.
5. Open **Tools > Options > Addons > Plugins**.
6. Enable **TS3 Whisper Indicator**.
7. If TeamSpeak asks to reload plugins or restart, do so.

## Build / validate the Stream Deck plugin on Windows

```powershell
cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\streamdeck-plugin
npm install
npm run build
```

The build command currently runs:

```powershell
node --check plugin.js
```

## Build / validate the Stream Deck plugin from WSL

You can validate the JavaScript from WSL. For installation, copy the final `.sdPlugin` directory into the Windows Stream Deck plugin directory.

```bash
cd /mnt/c/dev/teamspeak-streamdeck-show-state/TS3WhisperIndicator/streamdeck-plugin
npm install
npm run build
```

If you use Linux Node/npm inside WSL, remove `node_modules` and rerun `npm install --omit=dev` with Windows Node/npm before installing into Stream Deck, or run the Windows commands directly:

```bash
powershell.exe -NoProfile -Command "cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\streamdeck-plugin; npm install --omit=dev; npm run build"
```

## Native Linux Stream Deck plugin validation

Native Linux can validate syntax and JSON, but the plugin is declared Windows-only in `manifest.json` and is intended for the Windows Stream Deck application.

```bash
cd ~/dev/teamspeak-streamdeck-show-state/TS3WhisperIndicator/streamdeck-plugin
npm install
npm run build
python3 -m json.tool manifest.json >/dev/null
python3 -m json.tool package.json >/dev/null
```

## Install the Stream Deck plugin by copying the folder

1. Close the Stream Deck application.
2. Install production npm dependencies on Windows:

   ```powershell
   cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\streamdeck-plugin
   npm install --omit=dev
   ```

3. Create the destination directory:

   ```powershell
   New-Item -ItemType Directory -Force "$env:APPDATA\Elgato\StreamDeck\Plugins\com.example.ts3whisperindicator.sdPlugin"
   ```

4. Copy plugin files:

   ```powershell
   robocopy `
     "C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\streamdeck-plugin" `
     "$env:APPDATA\Elgato\StreamDeck\Plugins\com.example.ts3whisperindicator.sdPlugin" `
     /MIR /XD .git
   ```

   `robocopy` returns `0` through `7` for successful copy states. Values `8` or higher indicate failure.

   Because `/MIR` mirrors the destination, do not store personal files inside the destination `.sdPlugin` directory.

5. Start Stream Deck.
6. In the action list, open the **TeamSpeak** category.
7. Drag **TS3 Talk Status** onto a key.

## Install the Stream Deck plugin with the Stream Deck CLI

After installing the optional CLI:

```powershell
npm install -g @elgato/cli@latest
```

Link the plugin into Stream Deck:

```powershell
cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator\streamdeck-plugin
npm install --omit=dev
streamdeck link .
```

Package it as an installer file:

```powershell
cd C:\dev\teamspeak-streamdeck-show-state\TS3WhisperIndicator
streamdeck pack streamdeck-plugin
```

The generated `.streamDeckPlugin` file can be opened on Windows to install it through the Stream Deck application.

## Runtime checklist

1. Start TeamSpeak 3 with **TS3 Whisper Indicator** enabled.
2. Start Stream Deck with **TS3 Talk Status** placed on a key.
3. Confirm no other application is listening on `127.0.0.1:8765`.
4. The key should show:
   - black circle when idle,
   - blue circle when talking normally,
   - red circle when TeamSpeak reports whisper status through `isReceivedWhisper`.
5. If TeamSpeak reloads or unloads plugins, the Stream Deck key returns to idle and reconnects every 2 seconds.

## Troubleshooting

### CMake cannot find `websocketpp` or `asio`

Make sure the vcpkg packages were installed for `x64-windows` and that CMake uses the vcpkg toolchain file:

```powershell
C:\dev\vcpkg\vcpkg.exe list
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk
```

### CMake cannot find TeamSpeak SDK headers

Verify `TS3_PLUGIN_SDK_DIR` points to the SDK root, not to the `include` folder itself:

```powershell
Test-Path C:\dev\ts3client-pluginsdk\include\ts3_functions.h
Test-Path C:\dev\ts3client-pluginsdk\include\teamspeak\public_definitions.h
```

### Port 8765 is already in use

Find the process using the port:

```powershell
netstat -ano | findstr :8765
```

Stop the conflicting process or change the port consistently in both `ts3-plugin/plugin.cpp` and `streamdeck-plugin/plugin.js`.

### Stream Deck action stays idle

1. Confirm TeamSpeak plugin is enabled.
2. Confirm the TeamSpeak plugin DLL is in `%APPDATA%\TS3Client\plugins`.
3. Confirm Stream Deck copied `node_modules` with the plugin.
4. Restart TeamSpeak and Stream Deck.
5. Check whether anything is listening on `127.0.0.1:8765`:

   ```powershell
   netstat -ano | findstr :8765
   ```
