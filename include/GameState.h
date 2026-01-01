#pragma once
#include <Arduino.h>

// --- Hardware Pin Definitions ---
// Adjust these based on actual wiring. Using standard GPIOs for S3.
// --- Hardware Pin Definitions ---
// RE-MAPPED TO AVOID CONFLICT with Internal E-Ink (CS=5, DC=2, etc.)
#define PIN_BUTTON_START_PAUSE 12
#define PIN_BUTTON_HOME        13
#define PIN_BUTTON_AWAY        14
#define PIN_BUTTON_SHIFT       27

// E-Ink SPI Pins (Heltec Vision Master E213 Internal)
#define PIN_EPD_CS   5
#define PIN_EPD_DC   2
#define PIN_EPD_RST  3 
#define PIN_EPD_BUSY 4 
#define PIN_EPD_SCK  18
#define PIN_EPD_MOSI 23

// --- Game Constants ---
#define DEFAULT_GAME_DURATION_MS (10 * 60 * 1000) // 10 minutes
#define TIMER_SYNC_INTERVAL_MS 5000               // Force WebSocket sync every 5s

// --- Enumerations ---
enum GameStateStatus {
    STOPPED = 0, // Reset state, time = default
    RUNNING = 1, // Timer decrementing
    PAUSED  = 2  // Timer halted, resume from where left off
};

// --- Game State Structure ---
// Logic:
// If RUNNING: timeRemaining = savedTimeRemaining - (esp_timer_get_time() - lastStateChangeMicros) / 1000
// If PAUSED/STOPPED: timeRemaining = savedTimeRemaining
struct GameState {
    uint8_t homeScore;
    uint8_t awayScore;
    
    GameStateStatus status;
    
    int64_t savedTimeRemainingMs; // The time remaining when we last changed state (started or paused)
    int64_t lastStateChangeMicros; // Timestamp of the last state change (from esp_timer_get_time)
};
