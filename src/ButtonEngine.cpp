#include "ButtonEngine.h"

// Config
#define DEBOUNCE_MS 50
#define LONG_PRESS_MS 1500

ButtonEngine::ButtonEngine(GameStateManager &gameState)
    : _gameState(gameState) {
  // Map to pins defined in GameState.h
  _btnStart.pin = PIN_BUTTON_START_PAUSE;
  _btnHome.pin = PIN_BUTTON_HOME;
  _btnAway.pin = PIN_BUTTON_AWAY;
  _pinShift = PIN_BUTTON_SHIFT;
}

void ButtonEngine::begin() {
  pinMode(_btnStart.pin, INPUT_PULLUP);
  pinMode(_btnHome.pin, INPUT_PULLUP);
  pinMode(_btnAway.pin, INPUT_PULLUP);
  pinMode(_pinShift, INPUT_PULLUP);

  // Init states
  auto initBtn = [](ButtonState &b) {
    b.pressed = false;
    b.lastChange = 0;
    b.state = HIGH; // Pullup default
    b.pressTime = 0;
    b.handled = false;
  };
  initBtn(_btnStart);
  initBtn(_btnHome);
  initBtn(_btnAway);
}

void ButtonEngine::tick() {
  bool shift = (digitalRead(_pinShift) == LOW); // LOW means pressed (pullup)

  // START / PAUSE Button
  _checkButton(_btnStart, [&](bool longPress, bool shiftHeld) {
    if (longPress) {
      // SHIFT + START Long = RESET
      // If No shift? Just Toggle? Or maybe Long press reset is ALWAYS
      // shift+long? Spec: "SHIFT + START (long press ~1.5 seconds) -> RESET
      // GAME"
      if (shiftHeld) {
        Serial.println("Action: RESET GAME");
        _gameState.resetGame();
      }
    } else {
      // Short Press
      if (shiftHeld) {
        // SHIFT + START (short) -> Add +5 sec
        Serial.println("Action: ADD TIME");
        _gameState.addTime(5);
      } else {
        // Normal -> Toggle
        Serial.println("Action: TOGGLE PAUSE");
        _gameState.toggleStartPause();
      }
    }
  });

  // HOME Button
  _checkButton(_btnHome, [&](bool longPress, bool shiftHeld) {
    if (!longPress) { // Ignore long press for score, trigger on release or
                      // press logic?
      // Actually, for score, we want instant feedback? Or wait for debounce?
      // _checkButton triggers on RELEASE (click) or LONG PRESS timeout.
      // Let's implement trigger-on-press for responsiveness?
      // Better: Trigger on Press for normal, but careful with modifiers.
      // The constraint says "SHIFT + HOME -> -1".
      // So we just check shift at the moment of trigger.
      if (shiftHeld) {
        Serial.println("Action: HOME -1");
        _gameState.decrementHomeScore();
      } else {
        Serial.println("Action: HOME +1");
        _gameState.incrementHomeScore();
      }
    }
  });

  // AWAY Button
  _checkButton(_btnAway, [&](bool longPress, bool shiftHeld) {
    if (!longPress) {
      if (shiftHeld) {
        Serial.println("Action: AWAY -1");
        _gameState.decrementAwayScore();
      } else {
        Serial.println("Action: AWAY +1");
        _gameState.incrementAwayScore();
      }
    }
  });
}

void ButtonEngine::_checkButton(
    ButtonState &btn,
    std::function<void(bool longPress, bool shiftHeld)> callback) {
  int reading = digitalRead(btn.pin);
  unsigned long now = millis();

  // If state changed, reset debounce timer
  if (reading != btn.state) {
    btn.lastChange = now;
    btn.state = reading;
  }

  // Check stable state
  if ((now - btn.lastChange) > DEBOUNCE_MS) {
    // State is stable
    bool isPressed = (btn.state == LOW); // Active Low

    if (isPressed && !btn.pressed) {
      // TRANSITION: Just Pressed
      btn.pressed = true;
      btn.pressTime = now;
      btn.handled = false;
    } else if (!isPressed && btn.pressed) {
      // TRANSITION: Just Released
      btn.pressed = false;
      // If not handled yet (wasn't a long press), trigger short press
      if (!btn.handled) {
        bool shift = (digitalRead(_pinShift) == LOW);
        callback(false, shift); // Short press
        btn.handled = true;
      }
    } else if (isPressed && btn.pressed && !btn.handled) {
      // HELD
      if ((now - btn.pressTime) > LONG_PRESS_MS) {
        bool shift = (digitalRead(_pinShift) == LOW);
        callback(true, shift); // Long press
        btn.handled = true; // Mark as handled so release doesn't trigger again
      }
    }
  }
}
