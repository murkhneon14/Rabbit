#ifndef SPEAKER_H
#define SPEAKER_H

#include <Arduino.h>

// ============================================================
//  Speaker Audio Engine
//  Rich sound library ported from Desk Robot reference code.
//  Uses tone() for ESP32 compatibility.
// ============================================================

// Musical note frequencies
#define NOTE_C4   262
#define NOTE_D4   294
#define NOTE_E4   330
#define NOTE_F4   349
#define NOTE_G4   392
#define NOTE_A4   440
#define NOTE_B4   494
#define NOTE_C5   523
#define NOTE_D5   587
#define NOTE_E5   659
#define NOTE_F5   698
#define NOTE_G5   784
#define NOTE_A5   880
#define NOTE_C6  1047
#define NOTE_G6  1568

class Speaker {
private:
    uint8_t _pin;
    bool _muted = false;

    void playTone(uint16_t freq, uint16_t ms) {
        if (_muted || freq == 0) { delay(ms); return; }
        tone(_pin, freq, ms);
        delay(ms + 15);
        noTone(_pin);
    }

public:
    void begin(uint8_t pin) {
        _pin = pin;
        pinMode(_pin, OUTPUT);
        digitalWrite(_pin, LOW);
    }

    void setMute(bool m) { _muted = m; }
    bool isMuted() { return _muted; }
    void stop() { noTone(_pin); digitalWrite(_pin, LOW); }

    // ---- Basic Sounds ----
    void playStartup() {
        playTone(NOTE_C5, 100);
        playTone(NOTE_E5, 100);
        playTone(NOTE_G5, 100);
        playTone(NOTE_C5 * 2, 200);
    }

    void playClick() { playTone(1200, 12); }

    void playTaskComplete() {
        playTone(NOTE_E5, 80);
        playTone(NOTE_G5, 80);
        playTone(NOTE_A5, 80);
        playTone(NOTE_G5, 200);
    }

    void playPomodoroEnd() {
        // Victory fanfare
        int notes[] = {NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C6};
        for (int i = 0; i < 4; i++) { playTone(notes[i], 120); delay(20); }
        playTone(NOTE_G5, 80); delay(10); playTone(NOTE_C6, 300);
    }

    void playBreakEnd() {
        playTone(NOTE_C5, 200); delay(100);
        playTone(NOTE_E5, 200); delay(100);
        playTone(NOTE_C5, 200);
    }

    void playReminder() {
        playTone(NOTE_E5, 100); delay(80);
        playTone(NOTE_E5, 100);
    }

    void playCelebration() {
        uint16_t notes[] = {NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C5*2, NOTE_G5, NOTE_C5*2};
        uint16_t durs[]  = {100, 100, 100, 150, 100, 300};
        for (int i = 0; i < 6; i++) playTone(notes[i], durs[i]);
    }

    // ============================================================
    //  PET INTERACTION SOUNDS — from Desk Robot
    // ============================================================

    // Rising question: duh-DUH (1 tap → curious)
    void playHuh() {
        playTone(NOTE_G4, 90);
        delay(30);
        playTone(NOTE_C5, 140);
    }

    // Happy trill — alternating notes (2 taps → happy)
    void playPurr() {
        for (int i = 0; i < 5; i++) {
            playTone(NOTE_E5, 50);
            playTone(NOTE_G5, 50);
        }
        playTone(NOTE_C6, 80);
    }

    // Warbling confusion (3 taps → dizzy)
    void playDizzy() {
        for (int i = 0; i < 4; i++) {
            playTone(NOTE_A5, 40);
            playTone(NOTE_D5, 40);
            playTone(NOTE_F5, 40);
        }
    }

    // Descending alarm shriek x2 (4 taps → angry)
    void playScream() {
        for (int rep = 0; rep < 2; rep++) {
            for (int f = NOTE_G6; f >= NOTE_C5; f -= 80) {
                playTone(f, 18);
            }
            delay(60);
        }
    }

    // Ascending fanfare (5+ taps → wow)
    void playWow() {
        int wowNotes[] = {NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C6};
        for (int i = 0; i < 7; i++) {
            playTone(wowNotes[i], 55);
            delay(5);
        }
    }

    // R2-D2 style random chirps — idle whistle
    void playWhistle() {
        int pool[] = {NOTE_C5, NOTE_D5, NOTE_E5, NOTE_F5, NOTE_G5, NOTE_A5, NOTE_C6, NOTE_G6};
        int len = random(4, 9);
        for (int i = 0; i < len; i++) {
            playTone(pool[random(0, 8)], random(40, 130));
            delay(random(8, 40));
        }
    }

    // Gentle low snore — sleeping sounds
    void playSnore() {
        if (_muted) return;
        for (int f = 280; f >= 200; f -= 12) {
            playTone(f, 18);
        }
        delay(80);
        for (int f = 200; f <= 260; f += 15) {
            playTone(f, 14);
        }
    }
};

#endif
