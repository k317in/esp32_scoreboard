#pragma once
#include "GameStateManager.h"
#include <Arduino.h>
#include <functional>

// Definition of a button actions
enum ButtonAction {
  ACTION_HOME_PLUS,
  ACTION_HOME_MINUS,
  ACTION_AWAY_PLUS,
  ACTION_AWAY_MINUS,
  ACTION_TOGGLE_TIMER,
  ACTION_ADD_TIME,
  ACTION_RESET_GAME
};

class ButtonEngine {
public:
  ButtonEngine(GameStateManager &gameState);
  void begin();
  void tick(); // Call this in loop() often

private:
  GameStateManager &_gameState;

  struct ButtonState {
    uint8_t pin;
    bool pressed;             // Debounced state
    unsigned long lastChange; // Time of last raw change
    bool state;               // Current raw state
    unsigned long pressTime;  // When it was pressed (for long press)
    bool handled; // If the current press was already handled (for long press)
  };

  ButtonState _btnStart;
  ButtonState _btnHome;
  ButtonState _btnAway;
  uint8_t _pinShift;

  void
  _checkButton(ButtonState &btn,
               std::function<void(bool longPress, bool shiftHeld)> callback);
};
