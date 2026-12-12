# reaction-training-system

An ESP32-powered **4-button reaction time training system** featuring arcade buttons, LEDs, an interactive **128x64 OLED display**, adaptive difficulty pacing, and a persistent **Top 5 NVS leaderboard**.

**Current Release:** `v1.0` — Core Hardware & Firmware Complete

---

## Features

- **4 Working Arcade Buttons & LEDs:** Color-coded targets (Green, Yellow, Blue, Red) driven by hardware-seeded randomness (`esp_random()`).
- **Interactive OLED Display (SSD1306):**
  - **Setup Menu (`REACTION GAME v1.0`):** Choose between `1` and `20` rounds (default `5` rounds; `1 round = 5 presses`).
  - **Live Gameplay HUD:** Shows current round progress (`presses / total`), live reaction time in milliseconds (`ms`), and `WRONG BUTTON!` feedback.
  - **Game Over Summary:** Displays final average reaction time, celebrates a `*** NEW #1 BEST! ***` record, and offers quick replay/menu actions.
  - **Top 5 Leaderboard:** Displays the 5 fastest average reaction times alongside total lifetime games played.
- **Persistent Data Logging (ESP32 NVS):** Uses the ESP32 `Preferences` library (`"reaction"` namespace) to save the Top 5 scores and total games played across reboots and power cycles.
- **Adaptive Pacing:** Automatically tightens the delay between LED activations when reactions are under `500 ms` (down to `250–900 ms`) and eases the pace when reactions exceed `750 ms` (up to `2000–4500 ms`).

---

## Hardware

- ESP32 Dev Board
- 4x Arcade Buttons (Green, Yellow, Blue, Red)
- 4x LEDs (matching button colors) + current-limiting resistors
- 0.96" 128x64 I2C OLED Display (`SSD1306`, I2C address `0x3C`)
- Breadboard & Jumper Wires
- USB Cable

### Wiring & Pinout

Buttons are wired active-low using `INPUT_PULLUP` (button connects GPIO pin to `GND`). I2C is remapped to open right-side pins (`Wire.begin(5, 15)`).

| Component | Color / Signal | ESP32 Pin |
| :--- | :--- | :--- |
| **OLED Display** | SDA | `GPIO 5` (D5) |
| **OLED Display** | SCL | `GPIO 15` (D15) |
| **Button 0 / LED 0** | Green | Button `GPIO 19` (D19) / LED `GPIO 21` (D21) |
| **Button 1 / LED 1** | Yellow | Button `GPIO 22` (D22) / LED `GPIO 23` (D23) |
| **Button 2 / LED 2** | Blue | Button `GPIO 17` (TX2) / LED `GPIO 18` (D18) |
| **Button 3 / LED 3** | Red | Button `GPIO 4` (D4) / LED `GPIO 16` (RX2) |

---

## Controls & Menus

| Screen | Green | Yellow | Blue | Red |
| :--- | :--- | :--- | :--- | :--- |
| **Setup Menu** | Start Game | `+1` Round (max 20) | View Leaderboard | `-1` Round (min 1) |
| **Playing** | Hit when lit | Hit when lit | Hit when lit | Hit when lit |
| **Game Over** | Play Again | — | View Leaderboard | Change Rounds |
| **Leaderboard** | Return to Menu | Return to Menu | Return to Menu | Return to Menu |

---

## Setup & Upload

1. Install the **ESP32 board package** in the Arduino IDE (or PlatformIO).
2. Install the required libraries via Library Manager:
   - `Adafruit GFX Library`
   - `Adafruit SSD1306`
   - *(Built-in with ESP32 core: `Preferences`, `Wire`)*
3. Open [`reaction_training_system.ino`](reaction_training_system.ino), select your ESP32 board and COM port, and upload.

---

## Current Status

- ✅ Prototype Complete
- ✅ Multiple Buttons (4 working arcade buttons & LEDs)
- ✅ Data Logging (Persistent Top 5 NVS leaderboard & total games played)
- ✅ OLED Display (Setup menu, rounds/progress counter, live reaction time & leaderboard)
- ⬜ Bluetooth
- ⬜ Mobile App

---

## Future Ideas

- Batak-style reaction wall
- Sports-specific training
- Random patterns
- Memory mode
- AI difficulty adjustment
