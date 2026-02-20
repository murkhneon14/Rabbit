#ifndef TOUCH_HANDLER_H
#define TOUCH_HANDLER_H

#include <Arduino.h>
#include "config.h"

// ============================================================
//  Multi-tap Touch Handler for TTP223
//  Counts 1-5+ rapid taps, detects long press.
//  TTP223: HIGH = touched, LOW = not touched
// ============================================================

enum TouchEvent {
    TOUCH_NONE = 0,
    TOUCH_TAP_1,        // Single tap → CURIOUS
    TOUCH_TAP_2,        // Double tap → HAPPY
    TOUCH_TAP_3,        // Triple tap → DIZZY
    TOUCH_TAP_4,        // Quad tap   → ANGRY
    TOUCH_TAP_5PLUS,    // 5+ taps    → WOW overload
    TOUCH_LONG_PRESS    // Hold >1.5s → Clock / special action
};

class TouchHandler {
private:
    uint8_t _pin;

    // Debounced state
    bool _lastReading   = false;
    bool _currentState  = false;
    unsigned long _lastDebounce = 0;

    // Press tracking
    bool _fingerDown      = false;
    bool _longPressFired  = false;
    unsigned long _touchDownTime = 0;

    // Multi-tap counting
    int  _tapCount     = 0;
    unsigned long _lastTapTime = 0;

public:
    void begin(uint8_t pin) {
        _pin = pin;
        pinMode(_pin, INPUT);
    }

    bool isPressed() { return _fingerDown; }
    int  getPendingTaps() { return _tapCount; }

    TouchEvent update() {
        bool reading = digitalRead(_pin);
        unsigned long now = millis();

        // Debounce
        if (reading != _lastReading) _lastDebounce = now;
        _lastReading = reading;
        if ((now - _lastDebounce) < TOUCH_DEBOUNCE_MS) {
            return checkTapSettle(now);
        }

        bool prev = _currentState;
        _currentState = reading;

        // ---- Finger just pressed down ----
        if (_currentState && !prev) {
            _fingerDown     = true;
            _longPressFired = false;
            _touchDownTime  = now;
        }

        // ---- Finger held: long press check ----
        if (_currentState && _fingerDown && !_longPressFired) {
            if ((now - _touchDownTime) >= LONG_PRESS_MS) {
                _longPressFired = true;
                _tapCount = 0;   // cancel partial tap sequence
                return TOUCH_LONG_PRESS;
            }
        }

        // ---- Finger lifted ----
        if (!_currentState && prev) {
            _fingerDown = false;
            if (!_longPressFired) {
                _tapCount++;
                _lastTapTime = now;
            }
        }

        return checkTapSettle(now);
    }

private:
    // Check if tap sequence has settled (gap expired)
    TouchEvent checkTapSettle(unsigned long now) {
        if (_tapCount > 0 && !_fingerDown && (now - _lastTapTime >= TAP_GAP_MS)) {
            int taps = _tapCount;
            _tapCount = 0;

            if (taps >= 5) return TOUCH_TAP_5PLUS;
            switch (taps) {
                case 1: return TOUCH_TAP_1;
                case 2: return TOUCH_TAP_2;
                case 3: return TOUCH_TAP_3;
                case 4: return TOUCH_TAP_4;
                default: return TOUCH_TAP_5PLUS;
            }
        }
        return TOUCH_NONE;
    }
};

#endif
