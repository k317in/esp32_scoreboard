#pragma once
#include "GameStateManager.h"
#include <Arduino.h>
#include <GxEPD2_BW.h>

// Define the display class clearly.
// Using 2.13" B/W.
// User might need to change 'GxEPD2_213_B74' to match their exact panel.
// We'll forward declare or use the base class pointer if possible, but GxEPD2
// is template heavy. For simplicity, we define the concrete type here or in
// CPP. Let's use the 'GxEPD2_Display' helper macros in CPP, but here we need a
// reference.

class DisplayEngine {
public:
  DisplayEngine(GameStateManager &gameState);
  void begin();
  void tick();

private:
  GameStateManager &_gameState;

  struct {
    uint8_t home;
    uint8_t away;
    GameStateStatus status;
  } _lastRendered;

  bool _isBusy;

  void _drawFullUpdate();
  void _drawPartialUpdate();
  void _drawScreen(bool partial);
};
