import streamDeck, { SingletonAction } from "@elgato/streamdeck";
import WebSocket from "ws";

const ACTION_UUID = "com.example.ts3whisperindicator.talkstatus";
const TS3_STATUS_URL = "ws://127.0.0.1:8765";
const RECONNECT_DELAY_MS = 2000;

const STATE_TO_IMAGE = Object.freeze({
  idle: "images/idle.svg",
  talk: "images/talk.svg",
  whisper: "images/whisper.svg"
});

let currentState = "idle";
let socket = undefined;
let reconnectTimer = undefined;
let intentionallyClosed = false;

class TalkStatusAction extends SingletonAction {
  manifestId = ACTION_UUID;
  visibleActions = new Set();

  async onWillAppear(ev) {
    this.visibleActions.add(ev.action);
    await updateActionImage(ev.action, currentState);
  }

  onWillDisappear(ev) {
    this.visibleActions.delete(ev.action);
  }

  async updateAll(state) {
    await Promise.all([...this.visibleActions].map((action) => updateActionImage(action, state)));
  }
}

const talkStatusAction = new TalkStatusAction();
streamDeck.actions.registerAction(talkStatusAction);

function normalizeState(value) {
  return Object.prototype.hasOwnProperty.call(STATE_TO_IMAGE, value) ? value : "idle";
}

async function updateActionImage(action, state) {
  const image = STATE_TO_IMAGE[normalizeState(state)];
  try {
    await action.setImage(image);
  } catch (error) {
    streamDeck.logger.error(`Failed to set Stream Deck key image: ${error instanceof Error ? error.message : String(error)}`);
  }
}

function setCurrentState(state) {
  const nextState = normalizeState(state);
  if (currentState === nextState) {
    return;
  }

  currentState = nextState;
  void talkStatusAction.updateAll(currentState);
}

function scheduleReconnect() {
  if (intentionallyClosed || reconnectTimer !== undefined) {
    return;
  }

  reconnectTimer = setTimeout(() => {
    reconnectTimer = undefined;
    connectToTeamSpeakPlugin();
  }, RECONNECT_DELAY_MS);
}

function connectToTeamSpeakPlugin() {
  if (intentionallyClosed || socket?.readyState === WebSocket.OPEN || socket?.readyState === WebSocket.CONNECTING) {
    return;
  }

  socket = new WebSocket(TS3_STATUS_URL);

  socket.on("open", () => {
    streamDeck.logger.info(`Connected to TeamSpeak status WebSocket at ${TS3_STATUS_URL}`);
  });

  socket.on("message", (data) => {
    try {
      const message = JSON.parse(data.toString("utf8"));
      if (typeof message.state === "string") {
        setCurrentState(message.state);
      }
    } catch (error) {
      streamDeck.logger.warn(`Ignored invalid TeamSpeak status message: ${error instanceof Error ? error.message : String(error)}`);
    }
  });

  socket.on("close", () => {
    socket = undefined;
    setCurrentState("idle");
    scheduleReconnect();
  });

  socket.on("error", (error) => {
    streamDeck.logger.warn(`TeamSpeak status WebSocket error: ${error instanceof Error ? error.message : String(error)}`);
  });
}

function shutdown() {
  intentionallyClosed = true;
  if (reconnectTimer !== undefined) {
    clearTimeout(reconnectTimer);
    reconnectTimer = undefined;
  }

  if (socket !== undefined) {
    socket.close();
    socket = undefined;
  }
}

process.on("SIGINT", shutdown);
process.on("SIGTERM", shutdown);
process.on("beforeExit", shutdown);

connectToTeamSpeakPlugin();
await streamDeck.connect();
