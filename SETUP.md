# 🐰 Rabbit Productivity Companion — Setup Guide

A Tabbie-style productivity desk companion built with ESP32-C3, SSD1306 OLED, TTP223 touch sensor, and speaker.

## Hardware Setup

| Component       | GPIO Pin | Wire Color |
|----------------|----------|------------|
| OLED SDA       | GPIO 20  | —          |
| OLED SCL       | GPIO 21  | —          |
| OLED VCC       | 3.3V     | —          |
| OLED GND       | GND      | —          |
| TTP223 OUT     | GPIO 3   | —          |
| TTP223 VCC/GND | 3.3V/GND | —          |
| Speaker (+)    | GPIO 2   | Red        |
| Speaker (-)    | GND      | Black      |

## Step 1: Install PlatformIO

1. Open **VS Code**
2. Go to Extensions (`Ctrl+Shift+X`)
3. Search for **"PlatformIO IDE"** and install it
4. Restart VS Code
5. Wait for PlatformIO to finish installing (takes a few minutes)

## Step 2: Configure WiFi

Edit `firmware/src/config.h`:

```cpp
#define WIFI_SSID     "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"
```

## Step 3: Flash the Firmware

1. Open the `firmware/` folder in VS Code (File → Open Folder)
2. Connect your ESP32-C3 via USB
3. PlatformIO should auto-detect the board
4. Click the **→** (Upload) button in the bottom toolbar, OR run:
   ```
   pio run --target upload
   ```
5. Open Serial Monitor (🔌 icon) to see debug output

## Step 4: Open the Web Dashboard

1. Open `webapp/index.html` in your browser (just double-click it!)
2. The app will automatically connect to `broker.hivemq.com` via WebSocket
3. If your ESP32 is online, you'll see the status update in real-time

## How It Works

### Architecture
```
ESP32-C3 ←─ MQTT (tcp:1883) ──→ HiveMQ Public Broker
                                        ↕
Web Dashboard ←─ MQTT (wss:8884) ──→ HiveMQ Public Broker
```

Both the ESP32 and your browser connect to the **same free MQTT broker**. Messages flow bidirectionally:
- ESP32 **publishes** its status (mode, timer, stats)
- Web app **subscribes** and displays the data
- Web app **publishes** commands (start timer, set task, change mode)
- ESP32 **subscribes** and executes them

### MQTT Topics
| Topic | Direction | Description |
|-------|-----------|-------------|
| `rabbit/desk01/status` | ESP32 → Web | Device status JSON |
| `rabbit/desk01/pomodoro` | ESP32 → Web | Timer events |
| `rabbit/desk01/task` | ESP32 → Web | Task completion events |
| `rabbit/desk01/command` | Web → ESP32 | Commands to device |

### Device Modes (cycle with **double-tap**)
| Mode | Description |
|------|-------------|
| 🎭 Pet | Animated face with idle animations and blinking |
| 🕐 Clock | NTP-synced clock with date display |
| 🍅 Pomodoro | 25-min focus timer with progress bar |
| 📋 Task | Shows current task from web app |
| 📊 Stats | Today's focus time, sessions, streak |

### Touch Controls
| Gesture | Action |
|---------|--------|
| **Single tap** | Start/pause timer (Pomodoro mode) or complete task (Task mode) |
| **Double tap** | Switch to next mode |
| **Long press** | Reset timer (Pomodoro mode) |

### Smart Reminders
- 💧 **Hydration reminder** every 30 minutes (beep + visual)
- 🧘 **Stretch reminder** every 60 minutes

## Customization

### Change MQTT Broker
If you want to use your own broker (e.g., local Mosquitto):
1. Edit `firmware/src/config.h` → change `MQTT_BROKER` and `MQTT_PORT`
2. In the web dashboard, go to **Settings** and update broker details

### Change Topic Prefix
If multiple devices share a broker, give each a unique prefix:
```cpp
#define MQTT_PREFIX "rabbit/desk02"
```

### Change Timer Durations
In `config.h`:
```cpp
#define POMO_WORK_MINS    25   // Focus duration
#define POMO_BREAK_MINS   5    // Short break
#define POMO_LONG_BREAK_MINS 15 // Long break (every 4 sessions)
```

## Project Structure
```
rabbit/
├── firmware/               # ESP32 PlatformIO project
│   ├── platformio.ini      # Build configuration
│   └── src/
│       ├── config.h        # Pin/WiFi/MQTT settings
│       ├── main.cpp        # Main program
│       ├── face_renderer.h # OLED face expressions
│       ├── pomodoro.h      # Timer state machine
│       ├── mqtt_handler.h  # MQTT communication
│       ├── speaker.h       # Sound/melodies
│       └── touch_handler.h # Gesture detection
└── webapp/                 # Web companion dashboard
    ├── index.html          # Dashboard UI
    ├── styles.css          # Dark theme styling
    └── app.js              # MQTT logic & state
```

## Troubleshooting

| Issue | Fix |
|-------|-----|
| OLED blank | Check SDA/SCL wiring. Try I2C address `0x3D` instead of `0x3C` |
| WiFi won't connect | Double-check SSID/password in config.h. ESP32-C3 only supports 2.4GHz |
| MQTT not connecting | Check firewall. Try `test.mosquitto.org` as alternative broker |
| Touch not responding | Verify TTP223 gets 3.3V (not 5V). Check GPIO 3 |
| No sound | Check speaker polarity. GPIO 2 should go to the + (red) wire |
| Upload fails | Hold BOOT button during upload. Try different USB cable |
