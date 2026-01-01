#include "ButtonEngine.h"
#include "DisplayEngine.h"
#include "GameState.h"
#include "NetworkManager.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_wifi.h>

GameStateManager gameState;
ButtonEngine buttonEngine(gameState);
NetworkManager networkManager(gameState);
DisplayEngine displayEngine(gameState);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("--- BOOTING ---");

  // Heltec Vision Master E213 Vext Power Control
  // Fallback: GPIO 21 (Standard) Active LOW
  pinMode(21, OUTPUT);
  digitalWrite(21, LOW);
  delay(500);

  Serial.println("Vext ON");

  Serial.println("Init GameState...");
  gameState.begin();
  Serial.flush();

  Serial.println("Init Buttons (T-Display S3)...");
  buttonEngine.begin();
  Serial.flush();

  Serial.println("Init Network...");
  networkManager.begin();
  Serial.flush();

  Serial.println("Init Display (TFT_eSPI)...");
  displayEngine.begin();
  Serial.flush();

  Serial.println("Setup Done");
}

void loop() {
  // Main Execution Loop
  buttonEngine.tick();
  networkManager.tick();
  displayEngine.tick();

  static uint32_t lastPrint = 0;
  if (millis() - lastPrint > 5000) {
    Serial.println("Loop Running... IP: " + WiFi.softAPIP().toString());
    lastPrint = millis();
  }

  delay(5);
}
