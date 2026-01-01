#include "DisplayEngine.h"
#include <LittleFS.h>

DisplayEngine::DisplayEngine(GameStateManager &gameState)
    : _gameState(gameState) {
  _lastRendered.home = -1;
  _lastRendered.away = -1;
  _lastRendered.msRemaining = 0;
  _lastRendered.status = STOPPED;
}

void DisplayEngine::begin() {
  tft.init();
  tft.setRotation(3); // Landscape (USB right usually)
  tft.fillScreen(TFT_BLACK);

  // Initialize Sprite
  sprite.createSprite(320, 170); // Landscape WxH
  sprite.setSwapBytes(true);

  // Initial Draw
  drawScoreboard();
}

void DisplayEngine::tick() {
  // Check for updates
  GameState current = _gameState.getState();
  bool changed = false;

  if (current.homeScore != _lastRendered.home)
    changed = true;
  if (current.awayScore != _lastRendered.away)
    changed = true;

  // Calculate current MS
  int64_t currentMs = current.savedTimeRemainingMs;
  if (current.status == RUNNING) {
    currentMs -= (esp_timer_get_time() - current.lastStateChangeMicros) / 1000;
  }
  if (currentMs < 0)
    currentMs = 0;

  if (abs((int)(currentMs / 1000) - (int)(_lastRendered.msRemaining / 1000)) >
      0)
    changed = true;
  if (current.status != _lastRendered.status)
    changed = true;

  if (changed) {
    drawScoreboard();

    // Update State
    _lastRendered.home = current.homeScore;
    _lastRendered.away = current.awayScore;
    _lastRendered.msRemaining = currentMs;
    _lastRendered.status = current.status;
  }
}

void DisplayEngine::drawScoreboard() {
  GameState current = _gameState.getState();
  int64_t currentMs = current.savedTimeRemainingMs;
  if (current.status == RUNNING) {
    currentMs -= (esp_timer_get_time() - current.lastStateChangeMicros) / 1000;
  }
  if (currentMs < 0)
    currentMs = 0;

  // Clear Sprite
  sprite.fillSprite(TFT_BLACK);

  // --- HEADER ---
  // sprite.setTextColor(TFT_ORANGE, TFT_BLACK);
  // sprite.setTextDatum(TC_DATUM); // Top Center
  // sprite.drawString("ANTIGRAVITY", 160, 5, 2);

  // --- LABELS (Top) ---
  sprite.setTextColor(TFT_CYAN, TFT_BLACK);
  sprite.setTextDatum(TC_DATUM); // Top Center
  sprite.drawString("HOME", 80, 10, 4);
  sprite.drawString("AWAY", 240, 10, 4);

  // --- SCORES (Middle) ---
  sprite.setTextColor(TFT_GREEN, TFT_BLACK);
  sprite.setTextDatum(TC_DATUM);
  sprite.drawNumber(current.homeScore, 80, 60, 7);

  // Divider
  sprite.setTextColor(TFT_DARKGREY, TFT_BLACK);
  sprite.drawString("-", 160, 60, 4);

  // Away
  sprite.setTextColor(TFT_RED, TFT_BLACK);
  sprite.drawNumber(current.awayScore, 240, 60, 7);

  // --- TIMER (Bottom) ---
  // Convert ms to MM:SS
  int seconds = currentMs / 1000;
  int m = seconds / 60;
  int s = seconds % 60;
  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", m, s);

  // Status Color
  uint16_t timerColor = TFT_WHITE;
  if (current.status == RUNNING)
    timerColor = TFT_WHITE;
  else if (current.status == PAUSED)
    timerColor = TFT_YELLOW;
  else if (current.status == FINISHED)
    timerColor = TFT_RED;

  sprite.setTextColor(timerColor, TFT_BLACK);
  sprite.setTextDatum(TC_DATUM);           // Top Center
  sprite.drawString(timeStr, 160, 120, 7); // Font 7, Top Y=120 -> Bottom ~170

  // Push to Display
  sprite.pushSprite(0, 0);
}

void DisplayEngine::drawStatus(const char *status) {
  // Optional overlay
}
