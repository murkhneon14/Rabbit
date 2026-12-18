#ifndef CONFIG_H
#define CONFIG_H

// =============================================
// 🐰 Rabbit Productivity Companion - Config
// Edit YOUR WiFi and MQTT settings below!
// =============================================

// --- Pin Configuration (ESP32-C3) ---
#define PIN_SDA           20
#define PIN_SCL           21
#define PIN_TOUCH         3
#define PIN_SPEAKER       2

// --- OLED Display ---
#define SCREEN_WIDTH      128
#define SCREEN_HEIGHT     64
#define OLED_RESET        -1
#define OLED_I2C_ADDR     0x3C

// --- WiFi ---
// ⚠️ CHANGE THESE to your WiFi credentials!
#define WIFI_SSID         "YOUR_WIFI_NAME"
#define WIFI_PASSWORD     "YOUR_WIFI_PASSWORD"
#define WIFI_TIMEOUT_MS   30000

// --- MQTT ---
#define MQTT_BROKER       "broker.hivemq.com"
#define MQTT_PORT         1883
#define MQTT_CLIENT_ID    "rabbit_desk_01"
#define MQTT_PREFIX       "rabbit/desk01"

// Derived MQTT Topics
#define TOPIC_STATUS      MQTT_PREFIX "/status"
#define TOPIC_POMO        MQTT_PREFIX "/pomodoro"
#define TOPIC_TASK        MQTT_PREFIX "/task"
#define TOPIC_COMMAND     MQTT_PREFIX "/command"
#define TOPIC_STATS       MQTT_PREFIX "/stats"

// --- Pomodoro ---
#define POMO_WORK_MINS         25
#define POMO_BREAK_MINS        5
#define POMO_LONG_BREAK_MINS   15
#define POMO_LONG_BREAK_AFTER  4

// --- Reminders ---
#define HYDRATION_INTERVAL_MS  (30UL * 60 * 1000)
#define STRETCH_INTERVAL_MS    (60UL * 60 * 1000)

// --- Touch ---
#define TOUCH_DEBOUNCE_MS      50
#define DOUBLE_TAP_WINDOW_MS   400
#define TAP_GAP_MS             400    // ms silence = end of tap sequence
#define LONG_PRESS_MS          1500   // ms hold for clock / special

// --- NTP (IST = UTC+5:30) ---
#define NTP_SERVER        "pool.ntp.org"
#define GMT_OFFSET_SEC    19800
#define DAYLIGHT_OFFSET   0

// --- Intervals ---
#define DISPLAY_UPDATE_MS      100
#define MQTT_PUBLISH_MS        2000
#define BLINK_MIN_MS           3000
#define BLINK_MAX_MS           8000

#endif
