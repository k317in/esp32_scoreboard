#pragma once
#include "GameStateManager.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

class NetworkManager {
public:
  NetworkManager(GameStateManager &gameState);
  void begin();
  void tick(); // Check for broadcasts

private:
  GameStateManager &_gameState;
  AsyncWebServer _server;
  AsyncWebSocket _ws;

  unsigned long _lastBroadcast;

  void _onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                AwsEventType type, void *arg, uint8_t *data, size_t len);
  void
  _handleWebSocketMessage(void *arg, uint8_t *data, size_t len,
                          AsyncWebSocketClient *client); // Added declaration
  void _broadcastState();
  String _getStateJson();
};
