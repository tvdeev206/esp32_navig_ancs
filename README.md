# ESP32 ANCS Turn-by-Turn Navigator (iPhone + OLED HUD)

A standalone **ESP32 + 0.96" SSD1306 OLED** turn-by-turn navigation display using **Apple Notification Center Service (ANCS)** over Bluetooth Low Energy—no custom iPhone app required.

Supports **Apple Maps**, **Google Maps**, **Waze**, **Komoot**, and **Sygic** notifications from a paired iPhone.

## Project Structure

```text
esp32-ancs-navigator/
├── platformio.ini         # ESP32 + ESP32-ANCS-Notifications + Adafruit SSD1306
├── README.md
└── src/
    ├── main.cpp           # BLE ANCS receiver, buzzer alert, Serial simulator
    ├── nav_parser.h/.cpp  # App filter + distance/maneuver/street parser
    ├── nav_icons.h        # 36x36 crisp vector turn arrow icons
    └── oled_ui.h/.cpp     # 128x64 OLED HUD layout with auto-scrolling street names
```

## Hardware Wiring (Classic ESP32)

| Component Pin | Classic ESP32 Pin | Notes |
| :--- | :--- | :--- |
| **OLED VCC** | `3.3V` | 0.96" SSD1306 I²C (`0x3C`) |
| **OLED GND** | `GND` | |
| **OLED SDA** | `GPIO 21` | Default ESP32 I²C SDA |
| **OLED SCL** | `GPIO 22` | Default ESP32 I²C SCL |
| **Buzzer (+)** *(optional)* | `GPIO 25` | Short beep on new turn; set `BUZZER_PIN = -1` to disable |
| **Buzzer (-)** *(optional)* | `GND` | |

---

## Flashing with PlatformIO

1. Open `C:\Users\Windows\esp32-ancs-navigator` in VS Code with the **PlatformIO IDE** extension.
2. Click **Upload (`→`)** on the bottom status bar.
   *(Note: `board_build.partitions = huge_app.csv` is enabled in `platformio.ini` to give the BLE stack plenty of flash space.)*
3. Open the **Serial Monitor** (`115200` baud).

---

## Pairing with Your iPhone

1. On your iPhone, open **Settings → Bluetooth** and look for **`ESP32-Nav-HUD`**.
   - *(If iOS doesn't list it immediately in Settings, open the free **nRF Connect** app on iOS, connect to `ESP32-Nav-HUD`, and accept the iOS **Pair** popup.)*
2. Tap the **`(i)`** icon next to `ESP32-Nav-HUD` in iPhone Bluetooth Settings and ensure **Share System Notifications** is **ON**.
3. Start turn-by-turn navigation in **Apple Maps** or **Google Maps**, then **lock your iPhone screen** (or switch away from the Maps app so iOS sends turn banners over ANCS).

---

## Testing Without an iPhone (Built-in Serial Simulator)

Open the PlatformIO Serial Monitor (`115200` baud) and type:
* `DEMO` — cycles through all 7 maneuver icons (`Straight`, `Right`, `Keep Left`, `Roundabout`, `Left`, `U-Turn`, `Arrived`) on the OLED every 3 seconds.
* `TEST In 200 m, turn right onto Main Street` — tests any custom navigation text immediately.
