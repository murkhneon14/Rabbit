#ifndef MOCHI_PLAYER_H
#define MOCHI_PLAYER_H

#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "mochi_frames.h"

// ============================================================
//  Mochi Emote Frame Ranges
//  These define which frames in the 225-frame animation
//  correspond to each individual Mochi emote/expression.
//  
//  The 225-frame GIF contains all Dasai Mochi v2 emotes
//  played back-to-back. Each emote is roughly 15-25 frames.
//  
//  Adjust these ranges if the animation doesn't match!
//  You can find the right ranges by playing the full animation
//  and noting where each emote starts/ends.
// ============================================================
struct MochiEmote {
    const char* name;
    uint8_t startFrame;
    uint8_t endFrame;
};

// Approximate emote ranges based on Dasai Mochi v2 emote order
// These are the Mochi face reactions in sequence from the GIF
static const MochiEmote MOCHI_EMOTES[] = {
    {"idle",        0,   14},   // Default idle/blink
    {"happy",      15,   34},   // Happy smiling face
    {"love",       35,   54},   // Heart eyes love
    {"excited",    55,   74},   // Excited/surprised
    {"angry",      75,   94},   // Angry face
    {"sad",        95,  114},   // Sad/crying
    {"dizzy",     115,  134},   // Dizzy spiral eyes
    {"sleepy",    135,  154},   // Sleepy/drowsy
    {"celebrate", 155,  174},   // Celebration/party
    {"cool",      175,  194},   // Cool/sunglasses
    {"shock",     195,  214},   // Shocked/scared
    {"wink",      215,  224},   // Wink
};

static const uint8_t MOCHI_EMOTE_COUNT = sizeof(MOCHI_EMOTES) / sizeof(MOCHI_EMOTES[0]);

// ============================================================
//  Mochi Player Class
//  Handles rendering bitmap frames from the Mochi animation
//  on the SSD1306 OLED display using Adafruit_GFX drawBitmap
// ============================================================
class MochiPlayer {
private:
    Adafruit_SSD1306* _display;
    
    // Playback state
    bool _playing;
    bool _looping;
    uint8_t _startFrame;
    uint8_t _endFrame;
    uint8_t _currentFrame;
    unsigned long _lastFrameTime;
    uint16_t _frameDelay;
    
    // Full loop mode (plays all 225 frames continuously)
    bool _fullLoopMode;

public:
    MochiPlayer() : _display(nullptr), _playing(false), _looping(false),
                    _startFrame(0), _endFrame(0), _currentFrame(0),
                    _lastFrameTime(0), _frameDelay(100), _fullLoopMode(false) {}

    void begin(Adafruit_SSD1306* display) {
        _display = display;
    }

    // ---- Play a specific emote by name ----
    bool playEmote(const char* emoteName, bool loop = false) {
        for (uint8_t i = 0; i < MOCHI_EMOTE_COUNT; i++) {
            if (strcmp(emoteName, MOCHI_EMOTES[i].name) == 0) {
                return playRange(MOCHI_EMOTES[i].startFrame, MOCHI_EMOTES[i].endFrame, loop);
            }
        }
        // Emote not found — play idle
        return playRange(0, 14, loop);
    }

    // ---- Play a specific frame range ----
    bool playRange(uint8_t start, uint8_t end, bool loop = false) {
        if (!_display || end >= MOCHI_FRAME_COUNT) return false;
        _startFrame = start;
        _endFrame = end;
        _currentFrame = start;
        _looping = loop;
        _playing = true;
        _fullLoopMode = false;
        _lastFrameTime = millis();
        _frameDelay = 100;  // 100ms per frame = 10 FPS
        return true;
    }

    // ---- Play the full 225-frame animation on loop ----
    void playFullLoop() {
        _startFrame = 0;
        _endFrame = MOCHI_FRAME_COUNT - 1;
        _currentFrame = 0;
        _looping = true;
        _playing = true;
        _fullLoopMode = true;
        _lastFrameTime = millis();
        _frameDelay = 100;
    }

    // ---- Stop playback ----
    void stop() {
        _playing = false;
        _fullLoopMode = false;
    }

    // ---- Check if currently playing ----
    bool isPlaying() const { return _playing; }
    bool isFullLoop() const { return _fullLoopMode; }

    // ---- Update — call from main loop, returns true if a frame was drawn ----
    bool update() {
        if (!_playing || !_display) return false;

        unsigned long now = millis();
        if (now - _lastFrameTime < _frameDelay) return false;

        _lastFrameTime = now;

        // Draw current frame
        drawFrame(_currentFrame);

        // Advance frame
        _currentFrame++;
        if (_currentFrame > _endFrame) {
            if (_looping) {
                _currentFrame = _startFrame;
            } else {
                _playing = false;
            }
        }

        return true;
    }

    // ---- Draw a single bitmap frame from PROGMEM ----
    void drawFrame(uint8_t frameIndex) {
        if (!_display || frameIndex >= MOCHI_FRAME_COUNT) return;

        _display->clearDisplay();

        // Use drawBitmap — the Mochi frames are stored as 128x64 monochrome bitmaps
        // Each frame is 1024 bytes (128 * 64 / 8)
        _display->drawBitmap(
            0, 0,
            mochi_frames[frameIndex],
            MOCHI_WIDTH, MOCHI_HEIGHT,
            SSD1306_WHITE
        );

        _display->display();
    }

    // ---- Play an emote once (blocking) — used for intros/special moments ----
    void playEmoteBlocking(const char* emoteName) {
        for (uint8_t i = 0; i < MOCHI_EMOTE_COUNT; i++) {
            if (strcmp(emoteName, MOCHI_EMOTES[i].name) == 0) {
                for (uint8_t f = MOCHI_EMOTES[i].startFrame; f <= MOCHI_EMOTES[i].endFrame; f++) {
                    drawFrame(f);
                    delay(mochi_delays[f]);
                }
                return;
            }
        }
    }

    // ---- Get current frame index (for debugging) ----
    uint8_t getCurrentFrame() const { return _currentFrame; }
    
    // ---- Get emote name by index ----
    const char* getEmoteName(uint8_t index) const {
        if (index < MOCHI_EMOTE_COUNT) return MOCHI_EMOTES[index].name;
        return "unknown";
    }
    
    uint8_t getEmoteCount() const { return MOCHI_EMOTE_COUNT; }
};

#endif
