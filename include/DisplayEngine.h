#pragma once
#include "GameState.h"
#include "GameStateManager.h"
#include <Arduino.h>
#include <TFT_eSPI.h> // Hardware-specific library

// Font include handled by TFT_eSPI user setup or local
// #include <Fonts/FreeSansBold18pt7b.h>

class DisplayEngine {
public:
  DisplayEngine(GameStateManager &gameState);
  void begin();
  void tick();

private:
  GameStateManager &_gameState;
  TFT_eSPI tft = TFT_eSPI();
  TFT_eSprite sprite = TFT_eSprite(&tft); // Double buffering

  // Tracking for efficient updates
  struct RenderState {
    int home;
    int away;
    uint32_t msRemaining; // Store time to check for changes
    GameStateStatus status;
  } _lastRendered;

  void drawScoreboard();
  void drawStatus(const char *status);
};
