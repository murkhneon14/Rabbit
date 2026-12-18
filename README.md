# Rabbit

A small desk buddy I built to help me focus. It's an ESP32-C3 with a small ST7789 TFT for a face, a touch sensor and a tiny speaker, all inside a 3D printed case. It runs a pomodoro timer, shows the task you're working on, and has a bit of a personality. Tap it and it reacts, leave it alone for long enough and it gets bored and falls asleep.

Live site: https://rabbit-ak2d.vercel.app/

<p>
  <img src="media/faces.gif" width="240">
  <img src="media/faces-2.gif" width="240">
</p>

## What it does

- Pomodoro timer (25/5, with a long break after 4 sessions)
- Shows the current task, which you set from the web dashboard
- Reacts to taps: 1 tap is curious, 2 is happy, 3 is dizzy, 4 is angry
- Gets bored when idle: looks around, yawns and eventually sleeps
- Reminds you to drink water and stretch
- Keeps simple stats: focus time, sessions and streak

The dashboard (`webapp/`) talks to the device over Bluetooth using Web Bluetooth, so there's no server and no Wi-Fi setup. Just open it in Chrome or Edge and connect.

## Repo layout

```
firmware/   ESP32-C3 code (PlatformIO, Arduino framework)
webapp/     dashboard: timer, task list, device controls (plain HTML/JS)
landing/    landing page, deployed on Vercel
store/      Next.js pre-order page with Razorpay
media/      pictures and clips of the build
```

## Hardware

- ESP32-C3 board
- ST7789 TFT display (SPI)
- TTP223 touch sensor (GPIO 3)
- small speaker (GPIO 2)
- Li-ion battery with a charging module
- 3D printed case

![printed case](media/printed-case.jpg)

Here's the case being printed: [media/printing-case.mp4](media/printing-case.mp4)

## Running it

**Firmware:** open `firmware/` in VS Code with PlatformIO installed, plug in the board and upload. Pins and timer lengths are in `src/config.h`.

**Dashboard:** open `webapp/index.html` in Chrome, click connect and pick "Rabbit".

**Store:**
```
cd store
npm install
npm run dev
```
It needs `RAZORPAY_KEY_ID` and `RAZORPAY_KEY_SECRET` in `store/.env.local`.

More detail on wiring and troubleshooting is in [SETUP.md](SETUP.md). Some of it is from the older MQTT version, before I switched to Bluetooth.

## Known issue

Bluetooth keeps dropping when I use the dashboard, mostly on the task list page. It connects fine and then just disconnects on its own after a few actions there. I haven't pinned down whether it's the ESP32-C3 itself or my firmware. My guesses right now are a power dip when the radio runs at max TX power on battery, or the command handler doing too much work (display/sound) inside the BLE write callback. I put the project on pause for a bit because of this, and fixing it is the next thing I want to do.

## Next up

- fix the BLE disconnect
- better case (the current one still has some print artifacts lol)
- more animations
