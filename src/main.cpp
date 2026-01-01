#include "ButtonEngine.h"
#include "DisplayEngine.h"
#include "GameStateManager.h"
#include "NetworkManager.h"
#include <Arduino.h>

// Globals
GameStateManager gameState;
ButtonEngine buttonEngine(gameState);
NetworkManager networkManager(gameState);
DisplayEngine displayEngine(gameState);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("--- BOOTING ---");

  // Heltec Vext Power Control (Crucial for Display/Sensors)
  // Most Heltec boards use GPIO 21 to enable external power (Active LOW)
  pinMode(21, OUTPUT);
  digitalWrite(21, LOW);
  delay(100);

  Serial.println("Vext ON");

  Serial.println("Init GameState...");
  gameState.begin();
  Serial.flush();

  // Serial.println("Init Buttons...");
  // buttonEngine.begin();
  // Serial.flush();

  Serial.println("Init Network...");
  networkManager.begin();
  Serial.flush();

  // Serial.println("Init Display (GxEPD2)...");
  // displayEngine.begin();
  // Serial.flush();

  Serial.println("Setup Done");
}

void loop() {
  // Heartbeat debug (Optional: Blink onboard LED if known, e.g. 18 or 35? using
  // 21 might be bad if it's Vext) Just print for now or use standard
  // LED_BUILTIN if defined buttonEngine.tick();
  // buttonEngine.tick();
  networkManager.tick();
  // displayEngine.tick();

  static uint32_t lastPrint = 0;
  if (millis() - lastPrint > 5000) {
    Serial.println("Loop Running... IP: " + WiFi.softAPIP().toString());
    lastPrint = millis();
  }

  delay(5);
}
