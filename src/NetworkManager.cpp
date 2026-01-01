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
  WiFi.softAP("Scoreboard-WiFi",
              ""); // Open network for ease of use, or add password if
                   // requested. User said "Connect to ESP32 Wi-Fi AP".
  Serial.print("AP Started. IP: ");
  Serial.println(WiFi.softAPIP());

  // 3. WebSocket
  _ws.onEvent(std::bind(&NetworkManager::_onEvent, this, std::placeholders::_1,
                        std::placeholders::_2, std::placeholders::_3,
                        std::placeholders::_4, std::placeholders::_5,
                        std::placeholders::_6));
  _server.addHandler(&_ws);

  // 4. Static Files
  // Serve all files from root
  _server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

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
    // Send immediate state
    client->text(_getStateJson());
  } else if (type == WS_EVT_DATA) {
    _handleWebSocketMessage(arg, data, len, client);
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
  String json = _getStateJson();
  _ws.textAll(json);
}
