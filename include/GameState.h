#pragma once
#include <Arduino.h>

// --- Hardware Pin Definitions ---
// Adjust these based on actual wiring. Using standard GPIOs for S3.
// --- Hardware Pin Definitions (LilyGo T-Display S3) ---
// Built-in Buttons
#define PIN_BUTTON_START_PAUSE 0 // Key 1 (Boot)
#define PIN_BUTTON_HOME 14       // Key 2

// External Buttons (Connect to Headers) or use Boot/Home toggles for testing
#define PIN_BUTTON_AWAY 10  // Example: Pin 10 on header
#define PIN_BUTTON_SHIFT 11 // Example: Pin 11 on header

// Display pins are handled by TFT_eSPI User_Setup in platformio.ini

// --- Game Constants ---
#define DEFAULT_GAME_DURATION_MS (10 * 60 * 1000) // 10 minutes
#define TIMER_SYNC_INTERVAL_MS 5000 // Force WebSocket sync every 5s

// --- Enumerations ---
enum GameStateStatus {
  STOPPED = 0, // Reset state, time = default
  RUNNING = 1, // Timer decrementing
  PAUSED = 2,  // Timer halted, resume from where left off
  FINISHED = 3 // Timer reached 0
};

// --- Game State Structure ---
// Logic:
// If RUNNING: timeRemaining = savedTimeRemaining - (esp_timer_get_time() -
// lastStateChangeMicros) / 1000 If PAUSED/STOPPED: timeRemaining =
// savedTimeRemaining
struct GameState {
  uint8_t homeScore;
  uint8_t awayScore;

  GameStateStatus status;

  int64_t savedTimeRemainingMs; // The time remaining when we last changed state
                                // (started or paused)
  int64_t lastStateChangeMicros; // Timestamp of the last state change (from
                                 // esp_timer_get_time)
};
