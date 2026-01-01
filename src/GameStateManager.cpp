#include "GameStateManager.h"
#include <esp_timer.h>

GameStateManager::GameStateManager() {
  _dirty = false;
  resetGame();
}

void GameStateManager::begin() { resetGame(); }

void GameStateManager::resetGame() {
  _currentState.homeScore = 0;
  _currentState.awayScore = 0;
  _currentState.status = STOPPED;
  _currentState.savedTimeRemainingMs = DEFAULT_GAME_DURATION_MS;
  _currentState.lastStateChangeMicros = esp_timer_get_time();
  _dirty = true;
}

void GameStateManager::toggleStartPause() {
  if (_currentState.status == RUNNING) {
    // PAUSE
    // Calculate how much time passed and save it
    int64_t now = esp_timer_get_time();
    int64_t elapsedMs = (now - _currentState.lastStateChangeMicros) / 1000;
    _currentState.savedTimeRemainingMs -= elapsedMs;
    if (_currentState.savedTimeRemainingMs < 0)
      _currentState.savedTimeRemainingMs = 0;

    _setState(PAUSED);
  } else {
    // START (or RESUME)
    if (getTimeRemainingMs() <= 0) {
      // Can't start if time is 0
      return;
    }
    _setState(RUNNING);
  }
}

void GameStateManager::_setState(GameStateStatus newStatus) {
  _currentState.status = newStatus;
  _currentState.lastStateChangeMicros = esp_timer_get_time();
  _dirty = true;
}

int64_t GameStateManager::getTimeRemainingMs() const {
  if (_currentState.status != RUNNING) {
    return _currentState.savedTimeRemainingMs;
  }

  // If running, calculate delta
  int64_t now = esp_timer_get_time();
  int64_t elapsedMs = (now - _currentState.lastStateChangeMicros) / 1000;
  int64_t remaining = _currentState.savedTimeRemainingMs - elapsedMs;

  if (remaining < 0)
    return 0;
  return remaining;
}

GameState GameStateManager::getState() const {
  // Return a copy, but with time normalized?
  // No, return raw struct, let caller use getTimeRemainingMs for display logic
  // if they want calculated. However, for consistency, the struct in
  // _currentState holds 'saved' time. This is fine. The helper
  // getTimeRemainingMs() is for immediate display.
  return _currentState;
}

void GameStateManager::incrementHomeScore() {
  _currentState.homeScore++;
  _dirty = true;
}

void GameStateManager::incrementAwayScore() {
  _currentState.awayScore++;
  _dirty = true;
}

void GameStateManager::decrementHomeScore() {
  if (_currentState.homeScore > 0)
    _currentState.homeScore--;
  _dirty = true;
}

void GameStateManager::decrementAwayScore() {
  if (_currentState.awayScore > 0)
    _currentState.awayScore--;
  _dirty = true;
}

void GameStateManager::addTime(int seconds) {
  if (_currentState.status == RUNNING) {
    // Ideally pause while editing time, but user said "Short Press -> Add +5".
    // If running, we act as if we just "added" to the saved bank effectively.
    // Or simpler: just add to savedTimeRemainingMs.
    // But wait, if Running, 'savedTime' is the anchor.
    // Yes, increasing anchor increases result.
    _currentState.savedTimeRemainingMs += (seconds * 1000);
    // Note: does not reset start time, just extends the buffer.
  } else {
    _currentState.savedTimeRemainingMs += (seconds * 1000);
  }
  _dirty = true;
}

bool GameStateManager::isDirty() { return _dirty; }

void GameStateManager::clearDirty() { _dirty = false; }
