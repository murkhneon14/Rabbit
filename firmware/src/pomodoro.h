#ifndef POMODORO_H
#define POMODORO_H

#include <Arduino.h>
#include "config.h"

enum PomodoroState {
    POMO_IDLE,
    POMO_WORK,
    POMO_BREAK,
    POMO_LONG_BREAK,
    POMO_PAUSED
};

class Pomodoro {
private:
    PomodoroState _state = POMO_IDLE;
    PomodoroState _pausedFrom = POMO_IDLE;
    unsigned long _startTime = 0;
    unsigned long _pauseElapsed = 0;
    uint16_t _durationSec = 0;
    uint8_t _sessions = 0;
    uint32_t _totalFocusSec = 0;
    unsigned long _lastTickSec = 0;

public:
    void begin() { _state = POMO_IDLE; }

    void start() {
        _state = POMO_WORK;
        _durationSec = POMO_WORK_MINS * 60;
        _startTime = millis();
        _pauseElapsed = 0;
        _lastTickSec = _durationSec;
    }

    void pause() {
        if (_state == POMO_WORK || _state == POMO_BREAK || _state == POMO_LONG_BREAK) {
            _pausedFrom = _state;
            _pauseElapsed = millis() - _startTime;
            _state = POMO_PAUSED;
        }
    }

    void resume() {
        if (_state == POMO_PAUSED) {
            _startTime = millis() - _pauseElapsed;
            _state = _pausedFrom;
        }
    }

    void reset() {
        _state = POMO_IDLE;
        _sessions = 0;
        _totalFocusSec = 0;
    }

    void skip() {
        if (_state == POMO_WORK) {
            _sessions++;
            startBreak();
        } else if (_state == POMO_BREAK || _state == POMO_LONG_BREAK) {
            start();
        }
    }

    // Returns true when a phase just ended (caller should play sound)
    bool update() {
        if (_state == POMO_IDLE || _state == POMO_PAUSED) return false;

        unsigned long elapsed = (millis() - _startTime) / 1000;

        if (_state == POMO_WORK) {
            // Track focus time
            if (elapsed > _lastTickSec) {
                _totalFocusSec += (elapsed - _lastTickSec);
                _lastTickSec = elapsed;
            }
        }

        if (elapsed >= _durationSec) {
            if (_state == POMO_WORK) {
                _sessions++;
                startBreak();
                return true; // Work ended
            } else {
                start(); // Break ended, start new work
                return true;
            }
        }
        return false;
    }

    PomodoroState getState() { return _state; }
    
    uint16_t getRemainingSec() {
        if (_state == POMO_IDLE) return 0;
        if (_state == POMO_PAUSED) {
            unsigned long elapsed = _pauseElapsed / 1000;
            return (_durationSec > elapsed) ? _durationSec - elapsed : 0;
        }
        unsigned long elapsed = (millis() - _startTime) / 1000;
        return (_durationSec > elapsed) ? _durationSec - elapsed : 0;
    }

    float getProgress() {
        if (_durationSec == 0) return 0;
        uint16_t rem = getRemainingSec();
        return 1.0f - ((float)rem / _durationSec);
    }

    uint8_t getSessions()       { return _sessions; }
    uint32_t getTotalFocusSec() { return _totalFocusSec; }

    bool isWorkPhase() {
        return _state == POMO_WORK || (_state == POMO_PAUSED && _pausedFrom == POMO_WORK);
    }

private:
    void startBreak() {
        if (_sessions > 0 && (_sessions % POMO_LONG_BREAK_AFTER) == 0) {
            _state = POMO_LONG_BREAK;
            _durationSec = POMO_LONG_BREAK_MINS * 60;
        } else {
            _state = POMO_BREAK;
            _durationSec = POMO_BREAK_MINS * 60;
        }
        _startTime = millis();
        _pauseElapsed = 0;
        _lastTickSec = 0;
    }
};

#endif
