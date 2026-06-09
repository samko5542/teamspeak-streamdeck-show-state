# Stream Deck Plugin

This directory contains the Stream Deck SDK 2 plugin for TS3 Whisper Indicator.

## What it does

- Registers one key action named **TS3 Talk Status**.
- Connects to `ws://127.0.0.1:8765`.
- Reconnects every 2 seconds when the TeamSpeak plugin is not available or TeamSpeak reloads plugins.
- Maintains the latest TeamSpeak state.
- Updates every visible key instance immediately:
  - idle: `images/idle.svg` black circle
  - talk: `images/talk.svg` blue circle
  - whisper: `images/whisper.svg` red circle

## Requirements

- Windows 10 or newer
- Stream Deck 6.6 or newer
- Node.js 20 as provided by Stream Deck SDK 2 runtime
- npm for installing local dependencies during development

## Build / validation

From this directory:

```powershell
npm install
npm run build
```

The build command validates JavaScript syntax with Node.js:

```text
node --check plugin.js
```

No transpilation is required because `plugin.js` is an ES module that runs directly in the Stream Deck SDK 2 Node.js runtime.

## Install in Stream Deck

1. Close the Stream Deck application.
2. Run dependency installation once from this directory:

   ```powershell
   npm install --omit=dev
   ```

3. Copy this directory to the Stream Deck plugins folder and name it with the `.sdPlugin` suffix:

   ```text
   %APPDATA%\Elgato\StreamDeck\Plugins\com.example.ts3whisperindicator.sdPlugin
   ```

   The copied directory must contain `manifest.json`, `plugin.js`, `package.json`, `node_modules`, and the `images` folder.
4. Start the Stream Deck application.
5. In the right action list, open the **TeamSpeak** category.
6. Drag **TS3 Talk Status** onto a key.

## Runtime order

The Stream Deck plugin can be installed before the TeamSpeak plugin. If the TeamSpeak WebSocket server is not running, the Stream Deck plugin displays the idle icon and reconnects every 2 seconds until `ws://127.0.0.1:8765` is available.
