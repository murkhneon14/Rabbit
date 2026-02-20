#ifndef FACE_RENDERER_H
#define FACE_RENDERER_H

#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>

// ============================================================
//  Expression Enum — all possible face states
//  Includes pet reactions + idle animations + special states
// ============================================================
enum Expression {
    EXPR_NORMAL = 0,
    EXPR_HAPPY,
    EXPR_FOCUSED,
    EXPR_SLEEPY,
    EXPR_EXCITED,
    EXPR_SAD,
    EXPR_BLINK,
    EXPR_CELEBRATING,
    EXPR_LOVE,          // Heart eyes
    EXPR_DIZZY_FACE,    // Spiral eyes
    EXPR_YAWNING,       // Big O mouth + droopy eyes
    EXPR_STARGAZING,    // Sparkle eyes looking up
    EXPR_SUSPICIOUS,    // One eye bigger than other
    EXPR_ANGRY,         // Angry brows + tiny pupils
    EXPR_COUNT
};

class FaceRenderer {
private:
    Adafruit_SSD1306* _d;
    static const int LX = 38;   // Left eye center X
    static const int RX = 90;   // Right eye center X
    static const int EY = 30;   // Eye center Y
    static const int ER = 14;   // Eye radius
    static const int PR = 6;    // Pupil radius
    int _px = 0, _py = 0;       // Pupil offset

    void roundEye(int cx, int cy, int r, int pr) {
        _d->fillCircle(cx, cy, r, SSD1306_WHITE);
        _d->fillCircle(cx + _px, cy + _py, pr, SSD1306_BLACK);
        _d->fillCircle(cx + _px - 2, cy + _py - 2, 2, SSD1306_WHITE);  // highlight
    }

    void drawNormal() {
        roundEye(LX, EY, ER, PR);
        roundEye(RX, EY, ER, PR);
    }

    void drawHappy() {
        // ^_^ curved happy eyes
        for (int i = -12; i <= 12; i++) {
            int y = EY - 4 + (i * i) / 20;
            _d->drawPixel(LX + i, y, SSD1306_WHITE);
            _d->drawPixel(LX + i, y + 1, SSD1306_WHITE);
            _d->drawPixel(LX + i, y + 2, SSD1306_WHITE);
            _d->drawPixel(RX + i, y, SSD1306_WHITE);
            _d->drawPixel(RX + i, y + 1, SSD1306_WHITE);
            _d->drawPixel(RX + i, y + 2, SSD1306_WHITE);
        }
        // Small smile
        for (int i = -8; i <= 8; i++) {
            int y = 50 + (i * i) / 30;
            _d->drawPixel(64 + i, y, SSD1306_WHITE);
        }
    }

    void drawFocused() {
        // Narrowed determined eyes
        _d->fillRoundRect(LX - 14, EY - 5, 28, 12, 4, SSD1306_WHITE);
        _d->fillCircle(LX + _px, EY, PR - 1, SSD1306_BLACK);
        _d->fillRoundRect(RX - 14, EY - 5, 28, 12, 4, SSD1306_WHITE);
        _d->fillCircle(RX + _px, EY, PR - 1, SSD1306_BLACK);
        // Slight frown line above eyes
        _d->drawLine(LX - 10, EY - 10, LX + 6, EY - 12, SSD1306_WHITE);
        _d->drawLine(RX - 6, EY - 12, RX + 10, EY - 10, SSD1306_WHITE);
    }

    void drawSleepy() {
        // Half-closed droopy eyes
        _d->fillCircle(LX, EY + 2, ER, SSD1306_WHITE);
        _d->fillRect(LX - ER - 1, EY - ER - 1, ER * 2 + 2, ER + 2, SSD1306_BLACK);
        _d->fillCircle(LX, EY + 2, PR, SSD1306_BLACK);

        _d->fillCircle(RX, EY + 2, ER, SSD1306_WHITE);
        _d->fillRect(RX - ER - 1, EY - ER - 1, ER * 2 + 2, ER + 2, SSD1306_BLACK);
        _d->fillCircle(RX, EY + 2, PR, SSD1306_BLACK);

        // Zzz
        _d->setTextSize(1);
        _d->setTextColor(SSD1306_WHITE);
        _d->setCursor(105, 8);
        _d->print("z");
        _d->setCursor(112, 3);
        _d->print("Z");
    }

    void drawExcited() {
        // Big wide eyes with star highlight
        roundEye(LX, EY, ER + 2, PR + 1);
        roundEye(RX, EY, ER + 2, PR + 1);
        // Open mouth
        _d->fillCircle(64, 52, 6, SSD1306_WHITE);
        _d->fillCircle(64, 50, 6, SSD1306_BLACK);
    }

    void drawSad() {
        roundEye(LX, EY + 2, ER - 1, PR);
        roundEye(RX, EY + 2, ER - 1, PR);
        // Sad eyebrows
        _d->drawLine(LX - 10, EY - 12, LX + 8, EY - 8, SSD1306_WHITE);
        _d->drawLine(RX - 8, EY - 8, RX + 10, EY - 12, SSD1306_WHITE);
        // Tear drop
        _d->fillCircle(LX + 10, EY + 14, 2, SSD1306_WHITE);
        _d->fillTriangle(LX + 10, EY + 10, LX + 8, EY + 14, LX + 12, EY + 14, SSD1306_WHITE);
    }

    void drawBlink() {
        // Eyes as thin horizontal lines
        _d->fillRoundRect(LX - 12, EY - 1, 24, 3, 1, SSD1306_WHITE);
        _d->fillRoundRect(RX - 12, EY - 1, 24, 3, 1, SSD1306_WHITE);
    }

    void drawCelebrating() {
        drawHappy();
        // Sparkle particles
        int sparkles[][2] = {{15, 10}, {110, 8}, {20, 50}, {108, 48}, {64, 5}};
        for (int i = 0; i < 5; i++) {
            int sx = sparkles[i][0], sy = sparkles[i][1];
            _d->drawPixel(sx, sy, SSD1306_WHITE);
            _d->drawPixel(sx - 2, sy, SSD1306_WHITE);
            _d->drawPixel(sx + 2, sy, SSD1306_WHITE);
            _d->drawPixel(sx, sy - 2, SSD1306_WHITE);
            _d->drawPixel(sx, sy + 2, SSD1306_WHITE);
        }
    }

    // ---- NEW EXPRESSIONS ----

    void drawLove() {
        // Heart-shaped eyes ♥_♥
        // Left heart
        _d->fillCircle(LX - 5, EY - 3, 6, SSD1306_WHITE);
        _d->fillCircle(LX + 5, EY - 3, 6, SSD1306_WHITE);
        _d->fillTriangle(LX - 11, EY, LX + 11, EY, LX, EY + 12, SSD1306_WHITE);
        // Right heart
        _d->fillCircle(RX - 5, EY - 3, 6, SSD1306_WHITE);
        _d->fillCircle(RX + 5, EY - 3, 6, SSD1306_WHITE);
        _d->fillTriangle(RX - 11, EY, RX + 11, EY, RX, EY + 12, SSD1306_WHITE);
        // Blushing smile
        for (int i = -10; i <= 10; i++) {
            int y = 52 + (i * i) / 40;
            _d->drawPixel(64 + i, y, SSD1306_WHITE);
            _d->drawPixel(64 + i, y + 1, SSD1306_WHITE);
        }
    }

    void drawDizzyFace() {
        // Spiral/cross eyes — @ @
        // Left spiral
        _d->drawCircle(LX, EY, 12, SSD1306_WHITE);
        _d->drawCircle(LX, EY, 8, SSD1306_WHITE);
        _d->drawCircle(LX, EY, 4, SSD1306_WHITE);
        _d->fillCircle(LX, EY, 1, SSD1306_WHITE);
        // Right spiral
        _d->drawCircle(RX, EY, 12, SSD1306_WHITE);
        _d->drawCircle(RX, EY, 8, SSD1306_WHITE);
        _d->drawCircle(RX, EY, 4, SSD1306_WHITE);
        _d->fillCircle(RX, EY, 1, SSD1306_WHITE);
        // Wavy mouth
        for (int i = -10; i <= 10; i++) {
            int y = 52 + (int)(3.0f * sin(i * 0.8f));
            _d->drawPixel(64 + i, y, SSD1306_WHITE);
            _d->drawPixel(64 + i, y + 1, SSD1306_WHITE);
        }
    }

    void drawYawning() {
        // Droopy half-closed eyes
        _d->fillCircle(LX, EY + 4, ER - 2, SSD1306_WHITE);
        _d->fillRect(LX - ER, EY - ER, ER * 2, ER + 2, SSD1306_BLACK);
        _d->fillCircle(LX, EY + 4, PR - 1, SSD1306_BLACK);

        _d->fillCircle(RX, EY + 4, ER - 2, SSD1306_WHITE);
        _d->fillRect(RX - ER, EY - ER, ER * 2, ER + 2, SSD1306_BLACK);
        _d->fillCircle(RX, EY + 4, PR - 1, SSD1306_BLACK);

        // Big O mouth (yawn)
        _d->drawCircle(64, 52, 8, SSD1306_WHITE);
        _d->drawCircle(64, 52, 7, SSD1306_WHITE);
    }

    void drawStargazing() {
        // Star-shaped sparkle eyes ✧ (looking up)
        // Left star
        drawStar(LX, EY - 4, 10);
        // Right star
        drawStar(RX, EY - 4, 10);
        // Small amazed mouth
        _d->fillCircle(64, 52, 4, SSD1306_WHITE);
        _d->fillCircle(64, 51, 3, SSD1306_BLACK);
    }

    void drawStar(int cx, int cy, int r) {
        // 4-pointed star
        _d->drawLine(cx, cy - r, cx, cy + r, SSD1306_WHITE);       // vertical
        _d->drawLine(cx - r, cy, cx + r, cy, SSD1306_WHITE);       // horizontal
        int d = r * 7 / 10;  // diagonal length
        _d->drawLine(cx - d, cy - d, cx + d, cy + d, SSD1306_WHITE);
        _d->drawLine(cx + d, cy - d, cx - d, cy + d, SSD1306_WHITE);
        _d->fillCircle(cx, cy, 3, SSD1306_WHITE);  // bright center
    }

    void drawSuspicious() {
        // One eye big, one eye small — squinting
        roundEye(LX, EY, ER + 3, PR + 1);  // left eye big
        // Right eye: narrow squint
        _d->fillRoundRect(RX - 14, EY - 3, 28, 8, 3, SSD1306_WHITE);
        _d->fillCircle(RX + 2, EY + 1, PR - 2, SSD1306_BLACK);
        // Flat mouth
        _d->drawLine(56, 52, 72, 52, SSD1306_WHITE);
        _d->drawLine(56, 53, 72, 53, SSD1306_WHITE);
    }

    void drawAngry() {
        // Small furious eyes + heavy brows
        _d->fillCircle(LX, EY + 2, ER - 3, SSD1306_WHITE);
        _d->fillCircle(LX, EY + 2, PR - 2, SSD1306_BLACK);
        _d->fillCircle(RX, EY + 2, ER - 3, SSD1306_WHITE);
        _d->fillCircle(RX, EY + 2, PR - 2, SSD1306_BLACK);
        // Heavy angry brows (thick)
        _d->fillTriangle(LX - 16, EY - 8, LX + 12, EY - 16, LX + 12, EY - 8, SSD1306_WHITE);
        _d->fillTriangle(RX + 16, EY - 8, RX - 12, EY - 16, RX - 12, EY - 8, SSD1306_WHITE);
        // Gritting teeth mouth
        _d->drawLine(52, 52, 76, 52, SSD1306_WHITE);
        _d->drawLine(52, 53, 76, 53, SSD1306_WHITE);
        // Teeth lines
        for (int x = 55; x <= 73; x += 6) {
            _d->drawLine(x, 50, x, 55, SSD1306_WHITE);
        }
    }

public:
    void begin(Adafruit_SSD1306* display) { _d = display; }

    void setPupilOffset(int x, int y) {
        _px = constrain(x, -4, 4);
        _py = constrain(y, -4, 4);
    }

    void draw(Expression expr) {
        switch (expr) {
            case EXPR_NORMAL:      drawNormal(); break;
            case EXPR_HAPPY:       drawHappy(); break;
            case EXPR_FOCUSED:     drawFocused(); break;
            case EXPR_SLEEPY:      drawSleepy(); break;
            case EXPR_EXCITED:     drawExcited(); break;
            case EXPR_SAD:         drawSad(); break;
            case EXPR_BLINK:       drawBlink(); break;
            case EXPR_CELEBRATING: drawCelebrating(); break;
            case EXPR_LOVE:        drawLove(); break;
            case EXPR_DIZZY_FACE:  drawDizzyFace(); break;
            case EXPR_YAWNING:     drawYawning(); break;
            case EXPR_STARGAZING:  drawStargazing(); break;
            case EXPR_SUSPICIOUS:  drawSuspicious(); break;
            case EXPR_ANGRY:       drawAngry(); break;
            default:               drawNormal(); break;
        }
    }
};

#endif
