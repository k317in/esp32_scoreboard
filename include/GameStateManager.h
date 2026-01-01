#pragma once
#include "GameState.h"

class GameStateManager {
public:
  GameStateManager();

  void begin();

  // Core Actions
  void toggleStartPause();
  void resetGame();
  void incrementHomeScore();
  void incrementAwayScore();
  void decrementHomeScore();
  void decrementAwayScore();
  void addTime(int seconds);

  // Getters
  GameState getState() const;
  int64_t
  getTimeRemainingMs() const; // Dynamic calculation based on monotonic clock

  // Flag to check if state changed since last "ack" (for display/network)
  bool isDirty();
  void clearDirty();

private:
  GameState _currentState;
  bool _dirty;

  void _setState(GameStateStatus newStatus);
};
