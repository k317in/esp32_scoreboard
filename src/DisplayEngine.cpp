#include "DisplayEngine.h"
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

// --- DISPLAY SELECTION ---
// Select the display class matching the panel.
// GDEY0213B74 (250x122) is common.
#define GxEPD2_DISPLAY_CLASS GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>
#define GxEPD2_DRIVER_CLASS GxEPD2_213_B74

// Pins - Mapped from GameState.h or defined locally if not in header
// Re-using defines from GameState.h if available, else hardcode
#ifndef PIN_EPD_CS
#define PIN_EPD_CS 5
#define PIN_EPD_DC 2
#define PIN_EPD_RST 3
#define PIN_EPD_BUSY 4
#endif

GxEPD2_DISPLAY_CLASS display(GxEPD2_DRIVER_CLASS(PIN_EPD_CS, PIN_EPD_DC,
                                                 PIN_EPD_RST, PIN_EPD_BUSY));

DisplayEngine::DisplayEngine(GameStateManager &gameState)
    : _gameState(gameState) {
  _lastRendered.home = 255; // Force update
  _lastRendered.away = 255;
  _lastRendered.status = STOPPED;
  _isBusy = false;
}

void DisplayEngine::begin() {
  display.init(115200, true, 2,
               false); // Serial diag, initial reset, retry, busy
  // Initial Full Clear
  display.setRotation(1); // Landscape
  display.setTextColor(GxEPD_BLACK);

  // Draw Boot Screen (QR Code placeholder)
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setCursor(10, 30);
    display.setFont(&FreeSansBold9pt7b);
    display.println("Scoreboard AP:");
    display.println("192.168.4.1");

    // QR Code box
    display.drawRect(150, 10, 80, 80, GxEPD_BLACK);
    display.setCursor(160, 50);
    display.println("QR");
  } while (display.nextPage());

  delay(2000); // Show splash for 2s
}

void DisplayEngine::tick() {
  // Logic: Only update if GameState changed AND display is not busy.
  // However, GxEPD2 handles busy wait mostly.

  GameState current = _gameState.getState();

  // Check if meaningful change happened
  bool changed = (current.homeScore != _lastRendered.home) ||
                 (current.awayScore != _lastRendered.away) ||
                 (current.status != _lastRendered.status);

  if (changed) {
    // Decide Partial vs Full
    // If Logic: Always partial for speed, unless periodic full refresh needed?
    // E-ink constraint: Use partial for scores.

    Serial.println("Display: Updating...");
    _drawScreen(true); // Partial

    // Logic Update
    _lastRendered.home = current.homeScore;
    _lastRendered.away = current.awayScore;
    _lastRendered.status = current.status;
  }
}

void DisplayEngine::_drawScreen(bool partial) {
  if (partial) {
    display.setPartialWindow(0, 0, display.width(), display.height());
  } else {
    display.setFullWindow();
  }

  GameState current = _gameState.getState();

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // Layout: Left (Home), Right (Away), Top Middle (Status)
    // Scores
    display.setFont(&FreeSansBold18pt7b);
    display.setCursor(20, 80);
    display.print(current.homeScore);

    display.setCursor(180, 80);
    display.print(current.awayScore);

    // Labels
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(20, 30);
    display.print("HOME");

    display.setCursor(180, 30);
    display.print("AWAY");

    // Status Center
    display.setCursor(90, 110);
    if (current.status == RUNNING) {
      display.print("RUNNING");
    } else if (current.status == PAUSED) {
      display.print("PAUSED ");
    } else {
      display.print("READY  ");
    }

  } while (display.nextPage());
}
