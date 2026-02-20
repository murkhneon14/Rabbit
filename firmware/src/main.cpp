// =============================================
// 🐰 Rabbit Productivity Companion - Main
// ESP32-C3 | SSD1306 OLED | TTP223 | Speaker
// BLE (Bluetooth) connection to web dashboard
//
// PET MODE TOUCH INTERACTIONS:
//   1 tap   → CURIOUS  (huh? + eyes go wide)
//   2 taps  → HAPPY    (purr  + ^_^ eyes)
//   3 taps  → DIZZY    (spiral eyes confusion)
//   4 taps  → ANGRY    (scream + angry brows)
//   5+ taps → WOW      (overload fanfare)
//   Long press (>1.5s) → Show clock for 5s
//
// BOREDOM STAGES (idle in pet mode):
//   0-15s   → Gentle eye wander + breathing
//   15-30s  → Tracking invisible fly
//   30-50s  → Looking around suspiciously
//   50-70s  → Stargazing (sparkle eyes)
//   70-90s  → Getting bored, sighing
//   90-120s → Yawning + nodding off
//   120s+   → Deep sleep with Zzz + dream twitches
//
// DASHBOARD react: commands trigger expressions remotely
// FOCUS command: shows headband intro → starts pomodoro
// =============================================

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

#include "config.h"
#include "speaker.h"
#include "touch_handler.h"
#include "face_renderer.h"
#include "pomodoro.h"
#include "ble_handler.h"
#include "mochi_player.h"

// ---- Device Modes ----
enum DeviceMode { MODE_PET, MODE_CLOCK, MODE_POMODORO, MODE_TASK, MODE_STATS, MODE_MOCHI, MODE_COUNT };
const char* modeNames[] = {"pet", "clock", "pomodoro", "task", "stats", "mochi"};
const char* pomoStateNames[] = {"idle", "work", "break", "longbreak", "paused"};

// ---- Global Objects ----
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Speaker speaker;
TouchHandler touch;
FaceRenderer face;
Pomodoro pomo;
BLEHandler ble;
Preferences prefs;
MochiPlayer mochi;

// ---- State ----
DeviceMode currentMode = MODE_MOCHI;
char currentTask[64] = "No task set";
uint8_t streak = 0;
uint8_t tasksCompleted = 0;

// ---- Timers ----
unsigned long lastDisplay = 0;
unsigned long lastHydration = 0;
unsigned long lastStretch = 0;
unsigned long bootTime = 0;

// ---- Real-time clock sync (from dashboard via BLE) ----
unsigned long syncEpoch = 0;       // Unix epoch seconds at sync
unsigned long syncMillis = 0;      // millis() at sync moment
bool timeSynced = false;

// Returns current epoch seconds (if synced) or 0
unsigned long getCurrentEpoch() {
    if (!timeSynced) return 0;
    return syncEpoch + (millis() - syncMillis) / 1000;
}

// Days in month lookup
static const uint8_t daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};

// Convert epoch to time components
void epochToTime(unsigned long epoch, int &yr, int &mo, int &dy, int &hr, int &mn, int &sc) {
    sc = epoch % 60; epoch /= 60;
    mn = epoch % 60; epoch /= 60;
    hr = epoch % 24; epoch /= 24;
    // epoch is now days since 1970-01-01
    yr = 1970;
    while (true) {
        unsigned long diy = (yr % 4 == 0 && (yr % 100 != 0 || yr % 400 == 0)) ? 366 : 365;
        if (epoch < diy) break;
        epoch -= diy;
        yr++;
    }
    bool leap = (yr % 4 == 0 && (yr % 100 != 0 || yr % 400 == 0));
    mo = 0;
    for (mo = 0; mo < 12; mo++) {
        uint8_t dim = daysInMonth[mo];
        if (mo == 1 && leap) dim = 29;
        if (epoch < dim) break;
        epoch -= dim;
    }
    mo += 1;  // 1-based
    dy = epoch + 1;
}

// ============================================================
//  PHYSICS-BASED EYE SPRING SYSTEM
// ============================================================
struct EyeSpring {
    float pos;     // current position
    float vel;     // velocity
    float target;  // target position
    float k;       // spring constant
    float d;       // damping factor
};

EyeSpring eyeX = {0,  0,  0,  0.35f, 0.5f};   // horizontal offset
EyeSpring eyeY = {0,  0,  0,  0.35f, 0.5f};   // vertical offset
EyeSpring eyeH = {30, 0, 30,  0.40f, 0.4f};   // eye height (openness)

// ---- Pet Reaction State ----
float  angryAngle   = 0;
float  pupilOffsetL = 0;
float  pupilOffsetR = 0;
bool   isShivering  = false;

// ---- Reaction label (shown under eyes) ----
char reactionLabel[16] = "";

// ---- Timing ----
unsigned long reactionTimer = 0;
unsigned long clockUITimer  = 0;
unsigned long lastInteract  = 0;
unsigned long nextBlink     = 0;

// ---- Mochi idle timeout (10 min → Pet mode → Sleep) ----
unsigned long mochiLastInteract = 0;
#define MOCHI_IDLE_TIMEOUT_MS (10UL * 60 * 1000)  // 10 minutes

// ---- Mochi randomized emote playback ----
unsigned long mochiEmoteTimer = 0;
#define MOCHI_EMOTE_CYCLE_MS  4000  // Switch random emote every 4 seconds

// ---- Boredom sub-state for fly tracking ----
float flyX = 0, flyY = 0;
float flyVx = 2.5f, flyVy = 1.8f;
unsigned long lastBoredomAction = 0;
int   boredomStage = 0;

// ---- Pending actions (set by BLE callback, run in main loop) ----
volatile bool pendingFocusIntro = false;
volatile bool pendingReaction = false;
volatile bool pendingMochiEmote = false;
char pendingReactionName[20] = "";
char pendingFocusTask[64] = "";
char pendingMochiName[20] = "";

// ======== Forward Declarations ========
void handleTouch(TouchEvent evt);
void firePetReaction(int taps);
void updateDisplay();
void drawPetMode();
void drawClockMode();
void drawClockOverlay();
void drawPomodoroMode();
void drawTaskMode();
void drawStatsMode();
void handleReminders();
void onBLECommand(const char* cmd);
void saveStats();
void loadStats();
void drawHeader(const char* title);
void drawProgressBar(int x, int y, int w, int h, float progress);
String formatTime(uint16_t totalSec);
void updateEyePhysics();
void triggerReaction(const char* reaction);
void drawSparkle(int x, int y);
void drawFly(int x, int y);
void playFocusIntro();
void drawMochiMode();
void triggerMochiEmote(const char* emoteName);

// ======== SETUP ========
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n Rabbit Companion starting...");

    // I2C & Display
    Wire.begin(PIN_SDA, PIN_SCL);
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println("SSD1306 failed!");
        while (1) delay(1000);
    }
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(20, 28);
    display.print("Starting...");
    display.display();

    // Components
    speaker.begin(PIN_SPEAKER);
    touch.begin(PIN_TOUCH);
    face.begin(&display);
    mochi.begin(&display);
    pomo.begin();

    // Load saved stats
    loadStats();

    // Start BLE
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(10, 15);
    display.print("Bluetooth ON");
    display.setCursor(10, 30);
    display.print("Name: Rabbit");
    display.setCursor(10, 48);
    display.print("Open web dashboard");
    display.display();

    ble.begin(onBLECommand);
    delay(2000);

    // Ready!
    speaker.playStartup();
    display.clearDisplay();
    face.draw(EXPR_HAPPY);
    display.setTextSize(1);
    display.setCursor(25, 56);
    display.print("BLE Ready!");
    display.display();
    delay(1500);

    bootTime = millis();
    nextBlink = millis() + random(BLINK_MIN_MS, BLINK_MAX_MS);
    lastHydration = millis();
    lastStretch = millis();
    lastInteract = millis();
    lastBoredomAction = millis();
    mochiLastInteract = millis();
    mochiEmoteTimer = millis();
    reactionTimer = 0;
    clockUITimer = 0;

    // Boot into Mochi mode with randomized emotes
    currentMode = MODE_MOCHI;
    mochi.playEmote(MOCHI_EMOTES[random(0, MOCHI_EMOTE_COUNT)].name, true);

    Serial.println("Ready! (Mochi mode)");
}

// ======== MAIN LOOP ========
void loop() {
    unsigned long now = millis();

    // ---- Handle pending focus intro (from BLE thread) ----
    if (pendingFocusIntro) {
        pendingFocusIntro = false;
        playFocusIntro();
    }

    // ---- Handle pending reaction (from BLE thread) ----
    if (pendingReaction) {
        pendingReaction = false;
        triggerReaction(pendingReactionName);
    }

    // ---- Handle pending Mochi emote (from BLE thread) ----
    if (pendingMochiEmote) {
        pendingMochiEmote = false;
        triggerMochiEmote(pendingMochiName);
    }

    // ---- Mochi idle timeout: 10 min untouched → Pet mode → Sleep ----
    if (currentMode == MODE_MOCHI && (now - mochiLastInteract >= MOCHI_IDLE_TIMEOUT_MS)) {
        Serial.println("Mochi idle 10 min → Pet mode (sleep)");
        mochi.stop();
        currentMode = MODE_PET;
        lastInteract = millis() - 120000;  // Jump straight to sleep stage
        lastBoredomAction = millis();
    }

    // ---- Mochi randomized emote cycling ----
    if (currentMode == MODE_MOCHI && mochi.isPlaying() && (now - mochiEmoteTimer >= MOCHI_EMOTE_CYCLE_MS)) {
        mochiEmoteTimer = now;
        uint8_t randIdx = random(0, MOCHI_EMOTE_COUNT);
        mochi.playEmote(MOCHI_EMOTES[randIdx].name, true);
    }

    // Touch input
    TouchEvent evt = touch.update();
    if (evt != TOUCH_NONE) {
        lastInteract = now;
        lastBoredomAction = now;
        mochiLastInteract = now;  // Reset Mochi idle timer on touch
        handleTouch(evt);
    }

    // Pomodoro timer
    if (pomo.getState() != POMO_IDLE && pomo.getState() != POMO_PAUSED) {
        bool phaseEnded = pomo.update();
        if (phaseEnded) {
            if (pomo.isWorkPhase()) {
                speaker.playBreakEnd();
                ble.sendEvent("work_start");
            } else {
                speaker.playPomodoroEnd();
                ble.sendEvent("break_start");
            }
        }
    }

    // Clock overlay (long press)
    if (now < clockUITimer) {
        drawClockOverlay();
    }
    // Mochi animation update (runs independently of normal display)
    else if (currentMode == MODE_MOCHI && mochi.isPlaying()) {
        mochi.update();  // MochiPlayer handles its own frame timing
    }
    // Normal display
    else if (now - lastDisplay >= DISPLAY_UPDATE_MS) {
        lastDisplay = now;
        updateEyePhysics();
        updateDisplay();
    }

    // Reminders
    handleReminders();

    // BLE status
    ble.sendStatus(
        modeNames[currentMode],
        pomoStateNames[pomo.getState()],
        pomo.getRemainingSec(),
        pomo.getSessions(),
        pomo.getTotalFocusSec(),
        currentTask,
        streak,
        tasksCompleted
    );
}

// ============================================================
//  EYE PHYSICS
// ============================================================
void updateEyePhysics() {
    auto step = [](EyeSpring& e) {
        e.vel += (-e.k * (e.pos - e.target) - e.d * e.vel);
        e.pos += e.vel;
    };
    step(eyeX);
    step(eyeY);
    step(eyeH);
}

// ============================================================
//  TOUCH HANDLER
// ============================================================
void handleTouch(TouchEvent evt) {
    switch (evt) {
        case TOUCH_TAP_1:
            if (currentMode == MODE_PET) {
                firePetReaction(1);
            } else if (currentMode == MODE_MOCHI) {
                // Cycle through Mochi emotes
                speaker.playClick();
                static uint8_t mochiEmoteIdx = 0;
                mochiEmoteIdx = (mochiEmoteIdx + 1) % mochi.getEmoteCount();
                mochi.playEmote(mochi.getEmoteName(mochiEmoteIdx), true);
            } else if (currentMode == MODE_POMODORO) {
                speaker.playClick();
                if (pomo.getState() == POMO_IDLE) {
                    pomo.start();
                    ble.sendEvent("started");
                } else if (pomo.getState() == POMO_PAUSED) {
                    pomo.resume();
                    ble.sendEvent("resumed");
                } else {
                    pomo.pause();
                    ble.sendEvent("paused");
                }
            } else {
                // No tap-to-complete on task mode (prevents BLE disconnect)
                // Task completion is handled from the web dashboard
                speaker.playClick();
            }
            break;

        case TOUCH_TAP_2:
            if (currentMode == MODE_PET) {
                firePetReaction(2);
            } else {
                speaker.playClick();
                currentMode = (DeviceMode)((currentMode + 1) % MODE_COUNT);
                Serial.printf("Mode: %s\n", modeNames[currentMode]);
            }
            break;

        case TOUCH_TAP_3:
            if (currentMode == MODE_PET) {
                firePetReaction(3);
            } else {
                speaker.playClick();
                currentMode = MODE_PET;
            }
            break;

        case TOUCH_TAP_4:
            if (currentMode == MODE_PET) {
                firePetReaction(4);
            } else {
                speaker.playClick();
                currentMode = MODE_PET;
            }
            break;

        case TOUCH_TAP_5PLUS:
            if (currentMode == MODE_PET) {
                firePetReaction(5);
            } else {
                speaker.playClick();
                currentMode = MODE_PET;
            }
            break;

        case TOUCH_LONG_PRESS:
            speaker.playClick();
            if (currentMode == MODE_POMODORO) {
                pomo.reset();
                ble.sendEvent("reset");
            } else if (currentMode == MODE_MOCHI) {
                // Mochi → Pet
                mochi.stop();
                currentMode = MODE_PET;
                lastInteract = millis();
            } else if (currentMode == MODE_PET) {
                // Pet → Clock
                currentMode = MODE_CLOCK;
            } else if (currentMode == MODE_CLOCK) {
                // Clock → Mochi
                currentMode = MODE_MOCHI;
                mochiLastInteract = millis();
                mochiEmoteTimer = millis();
                mochi.playEmote(MOCHI_EMOTES[random(0, MOCHI_EMOTE_COUNT)].name, true);
            } else {
                // Any other mode → Mochi (entry point of cycle)
                currentMode = MODE_MOCHI;
                mochiLastInteract = millis();
                mochiEmoteTimer = millis();
                mochi.playEmote(MOCHI_EMOTES[random(0, MOCHI_EMOTE_COUNT)].name, true);
            }
            break;

        default: break;
    }
}

// ============================================================
//  PET REACTIONS — All spring-based (guaranteed to show)
// ============================================================
void firePetReaction(int taps) {
    angryAngle   = 0;
    pupilOffsetL = 0;
    pupilOffsetR = 0;
    isShivering  = false;
    reactionLabel[0] = '\0';

    switch (taps) {
        case 1:   // CURIOUS
            eyeH.target = 8;
            eyeX.target = 18;
            strncpy(reactionLabel, "huh?", sizeof(reactionLabel));
            speaker.playHuh();
            reactionTimer = millis() + 2500;
            break;
        case 2:   // HAPPY
            eyeH.target = 5;
            eyeX.target = 0;
            eyeY.target = -2;
            strncpy(reactionLabel, "^_^", sizeof(reactionLabel));
            speaker.playPurr();
            reactionTimer = millis() + 4000;
            break;
        case 3:   // DIZZY
            eyeH.target = 25;
            pupilOffsetL = -6;
            pupilOffsetR = 6;
            isShivering = true;
            strncpy(reactionLabel, "@_@", sizeof(reactionLabel));
            speaker.playDizzy();
            reactionTimer = millis() + 3000;
            break;
        case 4:   // ANGRY
            eyeH.target = 10;
            eyeY.target = 3;
            angryAngle = 15;
            strncpy(reactionLabel, ">_<", sizeof(reactionLabel));
            speaker.playScream();
            reactionTimer = millis() + 2500;
            break;
        default:  // 5+ WOW
            eyeH.target = 42;
            eyeX.target = random(-10, 11);
            strncpy(reactionLabel, "O_O!", sizeof(reactionLabel));
            speaker.playWow();
            reactionTimer = millis() + 3000;
            break;
    }
}

// ============================================================
//  DASHBOARD REACTION — spring-based, called from main loop
// ============================================================
void triggerReaction(const char* reaction) {
    String r = String(reaction);
    angryAngle   = 0;
    pupilOffsetL = 0;
    pupilOffsetR = 0;
    isShivering  = false;
    reactionLabel[0] = '\0';
    currentMode = MODE_PET;
    lastInteract = millis();

    if (r == "happy")           { eyeH.target=5;  eyeY.target=-2; strncpy(reactionLabel,"^_^",16); speaker.playPurr(); reactionTimer=millis()+4000; }
    else if (r == "love")       { eyeH.target=5;  eyeY.target=-3; strncpy(reactionLabel,"<3",16);  speaker.playPurr(); reactionTimer=millis()+4000; }
    else if (r == "excited")    { eyeH.target=42; eyeX.target=0;  strncpy(reactionLabel,"O_O!",16); speaker.playWow(); reactionTimer=millis()+3000; }
    else if (r == "dizzy")      { eyeH.target=25; pupilOffsetL=-6; pupilOffsetR=6; isShivering=true; strncpy(reactionLabel,"@_@",16); speaker.playDizzy(); reactionTimer=millis()+3000; }
    else if (r == "angry")      { eyeH.target=10; eyeY.target=3; angryAngle=15; strncpy(reactionLabel,">_<",16); speaker.playScream(); reactionTimer=millis()+3000; }
    else if (r == "sad")        { eyeH.target=15; eyeY.target=8;  strncpy(reactionLabel,"T_T",16); speaker.playHuh(); reactionTimer=millis()+3500; }
    else if (r == "sleepy")     { eyeH.target=3;  eyeY.target=4;  strncpy(reactionLabel,"-_-",16); speaker.playSnore(); reactionTimer=millis()+4000; }
    else if (r == "celebrate")  { eyeH.target=5;  eyeY.target=-2; isShivering=true; strncpy(reactionLabel,"WOOT!",16); speaker.playCelebration(); reactionTimer=millis()+4000; }
    else if (r == "suspicious") { eyeH.target=12; eyeX.target=20; strncpy(reactionLabel,"o_O",16); speaker.playHuh(); reactionTimer=millis()+3000; }
    else if (r == "stargazing") { eyeH.target=38; eyeY.target=-10; strncpy(reactionLabel,"*_*",16); speaker.playWow(); reactionTimer=millis()+3500; }
    else if (r == "whistle")    { strncpy(reactionLabel,"~_~",16); speaker.playWhistle(); reactionTimer=millis()+2000; }
    else                        { eyeH.target=8; eyeX.target=18; strncpy(reactionLabel,"huh?",16); speaker.playHuh(); reactionTimer=millis()+2500; }
}

// ============================================================
//  FOCUS INTRO — Simple text-only, runs from main loop
// ============================================================
void playFocusIntro() {
    // Frame 1: A TASK?!
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 10);
    display.print("A task?!");
    display.setTextSize(1);
    display.setCursor(30, 45);
    display.print("(O_O)");
    display.display();
    speaker.playHuh();
    delay(2000);

    // Frame 2: LET'S FOCUS
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(4, 5);
    display.print("LET'S");
    display.setCursor(4, 28);
    display.print("FOCUS!");
    display.setTextSize(1);
    display.setCursor(30, 52);
    display.print("(-_-)");
    display.display();
    speaker.playWow();
    delay(2000);

    // Frame 3: GO!
    display.clearDisplay();
    display.setTextSize(3);
    display.setCursor(35, 15);
    display.print("GO!");
    display.setTextSize(1);
    display.setCursor(20, 52);
    display.print("Starting timer...");
    display.display();
    speaker.playClick();
    delay(1500);

    // Now start the pomodoro
    pomo.start();
    currentMode = MODE_POMODORO;
    lastInteract = millis();
    ble.sendEvent("focus_started");
}

// ============================================================
//  DISPLAY RENDERING
// ============================================================
void updateDisplay() {
    display.clearDisplay();

    switch (currentMode) {
        case MODE_PET:      drawPetMode(); break;
        case MODE_CLOCK:    drawClockMode(); break;
        case MODE_POMODORO: drawPomodoroMode(); break;
        case MODE_TASK:     drawTaskMode(); break;
        case MODE_STATS:    drawStatsMode(); break;
        case MODE_MOCHI:    drawMochiMode(); break;
        default: break;
    }

    display.display();
}

// ============================================================
//  PET MODE — Physics-based animated face with rich personality
// ============================================================
void drawPetMode() {
    unsigned long now = millis();
    unsigned long idleTime = now - lastInteract;

    const int cX = 64, cY = 32, gap = 26, w = 28;

    // ---- Clear reaction when timer expires ----
    if (now >= reactionTimer && reactionTimer != 0) {
        angryAngle   = 0;
        pupilOffsetL = 0;
        pupilOffsetR = 0;
        isShivering  = false;
        eyeH.target = 30;
        eyeX.target = 0;
        eyeY.target = 0;
        reactionTimer = 0;
        reactionLabel[0] = '\0';
    }

    // ============================================================
    //  BOREDOM STAGES — Rich idle personality
    // ============================================================
    if (reactionTimer == 0) {

        // ---- STAGE 7: DEEP SLEEP (120s+) ----
        if (idleTime > 120000) {
            eyeH.target = 2;
            eyeX.target = 0;
            eyeY.target = 0;
            // Occasional snore
            if (now % 5000 < 50) speaker.playSnore();
            // Dream twitches — random small eye movements during sleep
            if (now % 8000 > 7800) {
                eyeX.target = random(-5, 6);
                eyeH.target = random(4, 10);  // briefly flutter open
            }
            if (now % 8000 > 7950) {
                eyeH.target = 2;  // close again
                eyeX.target = 0;
            }
        }
        // ---- STAGE 6: YAWNING & NODDING OFF (90-120s) ----
        else if (idleTime > 90000) {
            unsigned long cycle = (now - lastBoredomAction) % 12000;
            if (cycle < 3000) {
                eyeH.target = max(3.0f, 30.0f - (cycle / 100.0f));
                eyeY.target = 4;
            } else if (cycle < 5000) {
                eyeH.target = 40;
                eyeY.target = -3;
            } else {
                eyeH.target = 8;
                eyeX.target = sinf(now / 3000.0f) * 3.0f;
                eyeY.target = 3;
            }
        }
        // ---- STAGE 5: GETTING BORED (70-90s) ----
        else if (idleTime > 70000) {
            eyeH.target = 20;
            eyeY.target = 5;
            eyeX.target = sinf(now / 6000.0f) * 4.0f;
            if (now - lastBoredomAction > 15000) {
                speaker.playSnore();
                lastBoredomAction = now;
            }
        }
        // ---- STAGE 4: STARGAZING (50-70s) ----
        else if (idleTime > 50000) {
            eyeY.target = -8;
            eyeX.target = sinf(now / 5000.0f) * 5.0f;
            eyeH.target = 35;
            if (now - lastBoredomAction > 10000) {
                speaker.playWow();
                lastBoredomAction = now;
            }
        }
        // ---- STAGE 3: SUSPICIOUS LOOKING (30-50s) ----
        else if (idleTime > 30000) {
            float speed = now / 1500.0f;
            eyeX.target = sinf(speed) * 15.0f;
            eyeH.target = 20;
            if (now - lastBoredomAction > 12000) {
                speaker.playHuh();
                lastBoredomAction = now;
            }
        }
        // ---- STAGE 2: TRACKING INVISIBLE FLY (15-30s) ----
        else if (idleTime > 15000) {
            // Fly bounces around the screen
            flyX += flyVx;
            flyY += flyVy;
            if (flyX < -20 || flyX > 20) flyVx = -flyVx + random(-1, 2) * 0.3f;
            if (flyY < -10 || flyY > 10) flyVy = -flyVy + random(-1, 2) * 0.3f;
            flyVx = constrain(flyVx, -4.0f, 4.0f);
            flyVy = constrain(flyVy, -3.0f, 3.0f);

            // Eyes track the fly
            eyeX.target = flyX;
            eyeY.target = flyY;
            eyeH.target = 28;  // normal-ish, slightly alert

            // Draw a tiny fly dot on screen
            int flyScreenX = 64 + (int)(flyX * 2.5f);
            int flyScreenY = 32 + (int)(flyY * 2.0f);
            flyScreenX = constrain(flyScreenX, 5, 123);
            flyScreenY = constrain(flyScreenY, 5, 59);
            drawFly(flyScreenX, flyScreenY);
        }
        // ---- STAGE 1: GENTLE BREATHING & WANDER (0-15s) ----
        else {
            // Gentle sinusoidal eye movement
            eyeX.target = sinf(now / 4200.0f) * 7.0f;
            eyeY.target = cosf(now / 5800.0f) * 3.5f;
            // Subtle breathing: eye height pulses gently
            eyeH.target = 30 + sinf(now / 2000.0f) * 2.0f;
        }

        // Random idle whistle (awake only, < 90s)
        if (idleTime < 90000 && random(0, 10000) < 2) {
            speaker.playWhistle();
        }
    }

    // ---- Blinking (awake only, not during reactions) ----
    if (idleTime < 90000 && reactionTimer == 0) {
        if (now > nextBlink) {
            eyeH.target = 2;
            if (now > nextBlink + 160) {
                eyeH.target = 30;
                nextBlink = now + random(BLINK_MIN_MS, BLINK_MAX_MS);
            }
        }
    }

    // ---- Compute spring positions ----
    int ox = (int)eyeX.pos;
    int oy = (int)eyeY.pos;
    int lx = cX - gap + ox + (isShivering ? random(-1, 2) : 0);
    int rx = cX + gap + ox + (isShivering ? random(-1, 2) : 0);
    int y  = cY + oy  + (isShivering ? random(-1, 2) : 0);
    int h  = max(2, (int)eyeH.pos);

    // ---- Draw spring-based eyes ----
    display.fillRoundRect(lx - w/2, y - h/2 + (int)pupilOffsetL, w, h, 8, SSD1306_WHITE);
    display.fillRoundRect(rx - w/2, y - h/2 + (int)pupilOffsetR, w, h, 8, SSD1306_WHITE);

    // ---- Angry brows ----
    if (angryAngle > 0) {
        int ang = (int)angryAngle;
        display.fillTriangle(
            lx - 18, y - h/2 - 12,
            lx + 18, y - h/2 - 12 + ang,
            lx - 18, y - h/2 - 12 + ang,
            SSD1306_BLACK);
        display.fillTriangle(
            rx + 18, y - h/2 - 12,
            rx - 18, y - h/2 - 12 + ang,
            rx + 18, y - h/2 - 12 + ang,
            SSD1306_BLACK);
    }



    // ---- Sleeping Zzz ----
    if (idleTime > 120000) {
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        unsigned long anim = now % 3000;
        if (anim < 1000) { display.setCursor(108, 12); display.print("z"); }
        if (anim < 2000) { display.setCursor(114, 6);  display.print("Z"); }
        if (anim < 3000) { display.setCursor(120, 0);  display.print("Z"); }
    }

    // ---- BLE indicator (top-right, awake only) ----
    if (idleTime <= 90000) {
        if (ble.isConnected()) {
            display.fillRoundRect(118, 1, 9, 11, 2, SSD1306_WHITE);
            display.setTextSize(1);
            display.setTextColor(SSD1306_BLACK);
            display.setCursor(120, 2);
            display.print("B");
            display.setTextColor(SSD1306_WHITE);
        } else {
            display.setTextSize(1);
            display.setCursor(107, 2);
            display.print("BLE");
        }
    }
}

// ---- Draw a tiny fly (dot + wings) ----
void drawFly(int x, int y) {
    display.fillCircle(x, y, 1, SSD1306_WHITE);
    // Beating wings (alternate frames)
    if (millis() % 200 < 100) {
        display.drawLine(x - 2, y - 2, x - 4, y - 4, SSD1306_WHITE);
        display.drawLine(x + 2, y - 2, x + 4, y - 4, SSD1306_WHITE);
    } else {
        display.drawLine(x - 2, y - 1, x - 4, y - 1, SSD1306_WHITE);
        display.drawLine(x + 2, y - 1, x + 4, y - 1, SSD1306_WHITE);
    }
}

// ---- Draw sparkle ✦ ----
void drawSparkle(int x, int y) {
    display.drawPixel(x, y, SSD1306_WHITE);
    display.drawPixel(x - 2, y, SSD1306_WHITE);
    display.drawPixel(x + 2, y, SSD1306_WHITE);
    display.drawPixel(x, y - 2, SSD1306_WHITE);
    display.drawPixel(x, y + 2, SSD1306_WHITE);
    display.drawPixel(x - 1, y - 1, SSD1306_WHITE);
    display.drawPixel(x + 1, y - 1, SSD1306_WHITE);
    display.drawPixel(x - 1, y + 1, SSD1306_WHITE);
    display.drawPixel(x + 1, y + 1, SSD1306_WHITE);
}

// ---- Clock overlay (long-press popup) ----
void drawClockOverlay() {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    if (timeSynced) {
        unsigned long epoch = getCurrentEpoch();
        int yr, mo, dy, hr, mn, sc;
        epochToTime(epoch, yr, mo, dy, hr, mn, sc);

        // Big time HH:MM
        display.setTextSize(3);
        char timeBuf[6];
        snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hr, mn);
        int16_t x1, y1; uint16_t w, h;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 4);
        display.print(timeBuf);

        // Seconds
        display.setTextSize(1);
        char secBuf[4];
        snprintf(secBuf, sizeof(secBuf), ":%02d", sc);
        display.setCursor(100, 10);
        display.print(secBuf);

        // Date DD/MM/YYYY
        display.setTextSize(1);
        char dateBuf[12];
        snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d/%04d", dy, mo, yr);
        display.getTextBounds(dateBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 38);
        display.print(dateBuf);

        // Day of week (approximate)
        const char* days[] = {"Thu","Fri","Sat","Sun","Mon","Tue","Wed"};
        unsigned long totalDays = epoch / 86400;
        display.setCursor((128 - 18) / 2, 50);
        display.print(days[totalDays % 7]);
    } else {
        // Fallback: uptime
        unsigned long sec = (millis() - bootTime) / 1000;
        unsigned long mins = sec / 60;
        unsigned long hrs = mins / 60;

        display.setTextSize(3);
        char timeBuf[6];
        snprintf(timeBuf, sizeof(timeBuf), "%02lu:%02lu", hrs, mins % 60);
        int16_t x1, y1; uint16_t w, h;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 8);
        display.print(timeBuf);

        display.setTextSize(1);
        display.setCursor(35, 40);
        display.print("(uptime)");
        display.setCursor(15, 52);
        display.print("Sync via dashboard");
    }

    display.display();
}

void drawClockMode() {
    display.setTextColor(SSD1306_WHITE);

    if (timeSynced) {
        unsigned long epoch = getCurrentEpoch();
        int yr, mo, dy, hr, mn, sc;
        epochToTime(epoch, yr, mo, dy, hr, mn, sc);

        // Time HH:MM
        display.setTextSize(2);
        char timeBuf[6];
        snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hr, mn);
        int16_t x1, y1; uint16_t w, h;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 2);
        display.print(timeBuf);

        // Seconds
        display.setTextSize(1);
        char secBuf[4];
        snprintf(secBuf, sizeof(secBuf), ":%02d", sc);
        display.setCursor(97, 7);
        display.print(secBuf);

        // Separator
        display.drawLine(20, 22, 108, 22, SSD1306_WHITE);

        // Date DD/MM/YYYY
        display.setTextSize(1);
        char dateBuf[12];
        snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d/%04d", dy, mo, yr);
        display.getTextBounds(dateBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 30);
        display.print(dateBuf);

        // Day of week
        const char* days[] = {"Thursday","Friday","Saturday","Sunday","Monday","Tuesday","Wednesday"};
        unsigned long totalDays = epoch / 86400;
        const char* dayName = days[totalDays % 7];
        display.getTextBounds(dayName, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 46);
        display.print(dayName);
    } else {
        // Fallback: uptime
        unsigned long sec = (millis() - bootTime) / 1000;
        unsigned long mins = sec / 60;
        unsigned long hrs = mins / 60;

        display.setTextSize(2);
        char timeBuf[6];
        snprintf(timeBuf, sizeof(timeBuf), "%02lu:%02lu", hrs, mins % 60);
        int16_t x1, y1; uint16_t w, h;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 5);
        display.print(timeBuf);

        display.setTextSize(1);
        display.setCursor(30, 28);
        display.print("(uptime)");

        display.drawLine(10, 40, 118, 40, SSD1306_WHITE);
        display.setCursor(8, 48);
        display.print("Connect BLE to sync");
    }
}

void drawPomodoroMode() {
    PomodoroState state = pomo.getState();

    display.setTextSize(1);
    if (state == POMO_IDLE) {
        display.setCursor(30, 0);
        display.print("POMODORO");
    } else if (state == POMO_WORK || (state == POMO_PAUSED && pomo.isWorkPhase())) {
        display.setCursor(38, 0);
        display.print("FOCUS");
        display.fillCircle(30, 3, 3, SSD1306_WHITE);
    } else {
        display.setCursor(38, 0);
        display.print("BREAK");
    }

    if (state == POMO_IDLE) {
        display.setCursor(20, 25);
        display.setTextSize(1);
        display.print("Tap to start");
        display.setCursor(15, 45);
        display.print("25 min focus time");
    } else {
        uint16_t remain = pomo.getRemainingSec();
        display.setTextSize(3);
        char buf[6];
        snprintf(buf, sizeof(buf), "%02d:%02d", remain / 60, remain % 60);
        int16_t x1, y1; uint16_t w, h;
        display.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
        display.setCursor((128 - w) / 2, 14);
        display.print(buf);

        drawProgressBar(4, 48, 120, 6, pomo.getProgress());

        display.setTextSize(1);
        char sessBuf[16];
        snprintf(sessBuf, sizeof(sessBuf), "#%d", pomo.getSessions() + 1);
        display.setCursor(4, 58);
        display.print(sessBuf);

        if (state == POMO_PAUSED) {
            display.setCursor(80, 58);
            display.print("PAUSED");
        }
    }
}

void drawTaskMode() {
    drawHeader("CURRENT TASK");

    display.setTextSize(1);
    int y = 18;
    int len = strlen(currentTask);
    int pos = 0;
    while (pos < len && y < 54) {
        int lineLen = min(21, len - pos);
        char line[22];
        strncpy(line, currentTask + pos, lineLen);
        line[lineLen] = '\0';
        display.setCursor(4, y);
        display.print(line);
        y += 10;
        pos += lineLen;
    }

    // Show hint — tasks are completed from the web dashboard
    display.setCursor(8, 56);
    display.print("Complete via web");
}

void drawStatsMode() {
    drawHeader("TODAY'S STATS");

    display.setTextSize(1);

    uint32_t focusSec = pomo.getTotalFocusSec();
    char buf[32];
    snprintf(buf, sizeof(buf), "Focus:  %s", formatTime(focusSec).c_str());
    display.setCursor(4, 18);
    display.print(buf);

    snprintf(buf, sizeof(buf), "Pomos:  %d", pomo.getSessions());
    display.setCursor(4, 30);
    display.print(buf);

    snprintf(buf, sizeof(buf), "Tasks:  %d done", tasksCompleted);
    display.setCursor(4, 42);
    display.print(buf);

    snprintf(buf, sizeof(buf), "Streak: %d", streak);
    display.setCursor(4, 54);
    display.print(buf);
}

// ============================================================
//  MOCHI MODE — Randomized emote playback
// ============================================================
void drawMochiMode() {
    // If Mochi player is active, it handles its own rendering
    // via mochi.update() in the main loop.
    // This function only runs if Mochi isn't playing yet (startup)
    if (!mochi.isPlaying()) {
        // Start with a random emote
        uint8_t randIdx = random(0, MOCHI_EMOTE_COUNT);
        mochi.playEmote(MOCHI_EMOTES[randIdx].name, true);
        mochiLastInteract = millis();
        mochiEmoteTimer = millis();
    }
}

// ---- Trigger a specific Mochi emote (from BLE) ----
void triggerMochiEmote(const char* emoteName) {
    currentMode = MODE_MOCHI;
    lastInteract = millis();
    mochiLastInteract = millis();
    mochiEmoteTimer = millis();
    mochi.playEmote(emoteName, true);
    Serial.printf("Mochi emote: %s\n", emoteName);
}

// ======== HELPERS ========
void drawHeader(const char* title) {
    display.setTextSize(1);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(title, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((128 - w) / 2, 2);
    display.print(title);
    display.drawLine(0, 12, 128, 12, SSD1306_WHITE);
}

void drawProgressBar(int x, int y, int w, int h, float progress) {
    display.drawRect(x, y, w, h, SSD1306_WHITE);
    int fillW = (int)((w - 2) * constrain(progress, 0, 1));
    if (fillW > 0) {
        display.fillRect(x + 1, y + 1, fillW, h - 2, SSD1306_WHITE);
    }
}

String formatTime(uint16_t totalSec) {
    uint16_t hrs = totalSec / 3600;
    uint16_t mins = (totalSec % 3600) / 60;
    char buf[12];
    if (hrs > 0) snprintf(buf, sizeof(buf), "%dh %dm", hrs, mins);
    else snprintf(buf, sizeof(buf), "%dm", mins);
    return String(buf);
}

// ======== REMINDERS ========
void handleReminders() {
    unsigned long now = millis();
    if (currentMode != MODE_PET && currentMode != MODE_POMODORO) return;

    if (now - lastHydration >= HYDRATION_INTERVAL_MS) {
        lastHydration = now;
        speaker.playReminder();
        display.fillCircle(64, 32, 4, SSD1306_WHITE);
        display.fillTriangle(64, 24, 60, 32, 68, 32, SSD1306_WHITE);
        display.display();
        delay(800);
    }

    if (now - lastStretch >= STRETCH_INTERVAL_MS) {
        lastStretch = now;
        speaker.playReminder();
    }
}

// ======== BLE COMMANDS ========
void onBLECommand(const char* cmd) {
    Serial.printf("BLE cmd: %s\n", cmd);
    String c = String(cmd);

    if (c == "pomo:start")       { pomo.start(); currentMode = MODE_POMODORO; }
    else if (c == "pomo:pause")  { pomo.pause(); }
    else if (c == "pomo:resume") { pomo.resume(); }
    else if (c == "pomo:reset")  { pomo.reset(); }
    else if (c == "pomo:skip")   { pomo.skip(); }
    else if (c == "mode:pet")    { mochi.stop(); currentMode = MODE_PET; lastInteract = millis(); }
    else if (c == "mode:clock")  { mochi.stop(); currentMode = MODE_CLOCK; }
    else if (c == "mode:pomo")   { mochi.stop(); currentMode = MODE_POMODORO; }
    else if (c == "mode:task")   { mochi.stop(); currentMode = MODE_TASK; }
    else if (c == "mode:stats")  { mochi.stop(); currentMode = MODE_STATS; }
    else if (c == "mode:mochi")  { currentMode = MODE_MOCHI; mochiLastInteract = millis(); mochiEmoteTimer = millis(); mochi.playEmote(MOCHI_EMOTES[random(0, MOCHI_EMOTE_COUNT)].name, true); }
    else if (c == "mochi:stop")  { mochi.stop(); currentMode = MODE_PET; lastInteract = millis(); }
    else if (c.startsWith("time:")) {
        // Sync real time — dashboard sends Unix epoch seconds
        syncEpoch = strtoul(c.substring(5).c_str(), NULL, 10);
        syncMillis = millis();
        timeSynced = true;
        Serial.printf("Time synced: %lu\n", syncEpoch);
    }
    else if (c == "task:done") {
        // Task completed from web — show happy mochi celebration!
        tasksCompleted++;
        streak++;
        saveStats();
        strncpy(pendingMochiName, "happy", sizeof(pendingMochiName));
        pendingMochiEmote = true;
        strncpy(currentTask, "No task set", sizeof(currentTask));
        ble.sendEvent("task_done");
    }
    else if (c.startsWith("task:")) {
        strncpy(currentTask, c.substring(5).c_str(), sizeof(currentTask) - 1);
        currentTask[sizeof(currentTask) - 1] = '\0';
        currentMode = MODE_TASK;
    }
    else if (c.startsWith("focus:")) {
        // Set flag — main loop will handle display + start pomo
        strncpy(pendingFocusTask, c.substring(6).c_str(), sizeof(pendingFocusTask) - 1);
        pendingFocusTask[sizeof(pendingFocusTask) - 1] = '\0';
        strncpy(currentTask, pendingFocusTask, sizeof(currentTask));
        pendingFocusIntro = true;
    }
    else if (c.startsWith("react:")) {
        // Set flag — main loop will handle display
        strncpy(pendingReactionName, c.substring(6).c_str(), sizeof(pendingReactionName) - 1);
        pendingReactionName[sizeof(pendingReactionName) - 1] = '\0';
        pendingReaction = true;
    }
    else if (c.startsWith("mochi:")) {
        // Play specific Mochi emote — set flag for main loop
        strncpy(pendingMochiName, c.substring(6).c_str(), sizeof(pendingMochiName) - 1);
        pendingMochiName[sizeof(pendingMochiName) - 1] = '\0';
        pendingMochiEmote = true;
    }
    else if (c == "mute:on")  { speaker.setMute(true); }
    else if (c == "mute:off") { speaker.setMute(false); }
}

// ======== PERSISTENT STORAGE ========
void saveStats() {
    prefs.begin("rabbit", false);
    prefs.putUChar("streak", streak);
    prefs.putUChar("tasksDone", tasksCompleted);
    prefs.end();
}

void loadStats() {
    prefs.begin("rabbit", true);
    streak = prefs.getUChar("streak", 0);
    tasksCompleted = prefs.getUChar("tasksDone", 0);
    prefs.end();
}
