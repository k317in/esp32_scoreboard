#include "NetworkManager.h"
#include <LittleFS.h>

NetworkManager::NetworkManager(GameStateManager &gameState)
    : _gameState(gameState), _server(80), _ws("/ws") {
  _lastBroadcast = 0;
}

void NetworkManager::begin() {
  // 1. Filesystem
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS Mount Failed");
    return;
  }

  // 2. Wi-Fi AP
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Scoreboard-WiFi", "");
  Serial.print("AP Started. IP: ");
  Serial.println(WiFi.softAPIP());

  // 3. WebSocket
  _ws.onEvent(std::bind(&NetworkManager::_onEvent, this, std::placeholders::_1,
                        std::placeholders::_2, std::placeholders::_3,
                        std::placeholders::_4, std::placeholders::_5,
                        std::placeholders::_6));
  _server.addHandler(&_ws);

  // 4. Static Files
  _server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  // Captive Portal / Catch-All
  _server.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });

  // 5. Start Server
  _server.begin();
  Serial.println("HTTP Server Started");
}

void NetworkManager::tick() {
  // Check Dirty
  if (_gameState.isDirty()) {
    _broadcastState();
    _gameState.clearDirty();
    _lastBroadcast = millis();
  }

  // Heartbeat every 5s to sync timer
  if (millis() - _lastBroadcast > TIMER_SYNC_INTERVAL_MS) {
    _broadcastState();
    _lastBroadcast = millis();
  }

  _ws.cleanupClients();
}

void NetworkManager::_onEvent(AsyncWebSocket *server,
                              AsyncWebSocketClient *client, AwsEventType type,
                              void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("Client connected: %u\n", client->id());
    _broadcastState(); // Send immediate sync
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len &&
        info->opcode == WS_TEXT) {

      // Parse JSON
      JsonDocument doc; // Dynamic or fixed? Stack is fine for small
      DeserializationError error = deserializeJson(doc, data, len);
      if (error) {
        Serial.println("JSON Error");
        return;
      }

      const char *cmd = doc["cmd"];
      Serial.print("WS Command: ");
      Serial.println(cmd);

      if (strcmp(cmd, "home_plus") == 0)
        _gameState.incrementHomeScore();
      else if (strcmp(cmd, "away_plus") == 0)
        _gameState.incrementAwayScore();
      else if (strcmp(cmd, "toggle_pause") == 0) {
        _gameState.toggleStartPause();
      } else if (strcmp(cmd, "reset") == 0) {
        _gameState.resetGame();
      }

      // Feedback handled by tick() -> broadcast
    }
  }
}

void NetworkManager::_handleWebSocketMessage(void *arg, uint8_t *data,
                                             size_t len,
                                             AsyncWebSocketClient *client) {
  // Parse incoming JSON command
  // Expected format: {"cmd": "action_name"}
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, data, len);

  if (error) {
    Serial.print("WS Parse Error: ");
    Serial.println(error.c_str());
    return;
  }

  const char *cmd = doc["cmd"];
  if (!cmd)
    return;

  Serial.print("WS Command: ");
  Serial.println(cmd);

  if (strcmp(cmd, "toggle_pause") == 0) {
    _gameState.toggleStartPause();
  } else if (strcmp(cmd, "reset") == 0) {
    _gameState.resetGame();
  } else if (strcmp(cmd, "home_plus") == 0) {
    _gameState.incrementHomeScore();
  } else if (strcmp(cmd, "away_plus") == 0) {
    _gameState.incrementAwayScore();
  }
  // Add others if needed (e.g. minus, etc)
}

String NetworkManager::_getStateJson() {
  JsonDocument doc;
  GameState state = _gameState.getState();

  doc["h"] = state.homeScore;
  doc["a"] = state.awayScore;
  // Status: 0=Stopped, 1=Running, 2=Paused
  doc["s"] = (int)state.status;
  // Time remaining in SECONDS for display
  doc["t"] = _gameState.getTimeRemainingMs() / 1000;

  String output;
  serializeJson(doc, output);
  return output;
}

void NetworkManager::_broadcastState() {
  GameState state = _gameState.getState();

  // Calculate current MS (same logic as DisplayEngine)
  int64_t currentMs = state.savedTimeRemainingMs;
  if (state.status == RUNNING) {
    currentMs -= (esp_timer_get_time() - state.lastStateChangeMicros) / 1000;
  }
  if (currentMs < 0)
    currentMs = 0;

  JsonDocument doc;
  doc["h"] = state.homeScore;
  doc["a"] = state.awayScore;
  doc["s"] = (int)state.status;
  doc["t"] = (int)(currentMs / 1000); // Seconds for App.js

  String output;
  serializeJson(doc, output);
  _ws.textAll(output);
}
