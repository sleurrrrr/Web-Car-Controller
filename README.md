# WebCarController — Zero-Latency ESP32 Wi-Fi RC Car with Ultrasonic Auto-Brake

![Platform](https://img.shields.io/badge/Platform-ESP32%20DevKit-00979D?style=for-the-badge&logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Framework-PlatformIO%20%2F%20Arduino-FF7F00?style=for-the-badge&logo=platformio&logoColor=white)
![Protocol](https://img.shields.io/badge/Protocol-Wi--Fi%20AP%20%2B%20WebSocket-22D3EE?style=for-the-badge)
![Frontend](https://img.shields.io/badge/Web%20UI-HTML5%20%2F%20CSS3%20%2F%20Vanilla%20JS-34D399?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-slate?style=for-the-badge)

**WebCarController** is an embedded IoT & robotics project transforming an ESP32 DevKit RC car into a **zero-delay, browser-controlled vehicle** powered by a standalone Wi-Fi Access Point (`192.168.4.1`) and low-latency **WebSocket** communication. Designed around an **Input–Process–Output (IPO)** architecture, it combines instant laptop keyboard control (`WASD` & Arrow keys), real-time ultrasonic **auto-brake collision protection**, non-blocking motor ramping, and an embedded neon-minimalist telemetry HUD served directly from the ESP32 Flash memory—requiring **zero mobile apps or internet access**.

<img width="303" height="218" alt="image" src="https://github.com/user-attachments/assets/0fde639d-9226-4f76-8c1e-53a0cecab037" />
<img width="531" height="464" alt="image" src="https://github.com/user-attachments/assets/a971393f-2319-4024-acea-7edee45bf868" />

---

## Key Features

* **Zero-Delay Keyboard Engine (`WASD` + Arrow Keys):** Uses a JavaScript `Set`-based edge-triggered state machine that ignores OS key-repeat (`e.repeat`) and prevents browser scroll, enabling instant single-axis and diagonal maneuvers (`W+A`, `W+D`, `S+A`, `S+D`).
* **Low-Latency Wi-Fi AP + WebSocket (`~2–10 ms`):** Runs the ESP32 as a dedicated Access Point (`"mobil remot ngawi"`) with `WiFi.setSleep(false)` and maximum PCB antenna output (`WIFI_POWER_19_5dBm`) for extended range and minimal jitter.
* **Embedded Flash Web UI (`PROGMEM`):** Full HTML5/CSS3/JS dashboard stored in [`src/web_ui.h`](src/web_ui.h) and served on HTTP port `80`, complete with an 8-way direction vector radar, live telemetry bars, and a lightweight Canvas 2D neon starfield background.
* **Ultrasonic Auto-Brake (`<= 17 cm`) with Live Toggle:** Samples an HC-SR04 sensor every `25 ms` (protected by a `1kΩ` / `2kΩ` voltage divider) and blocks forward motion (`'F'`, `'G'`, `'H'`) when an obstacle is detected within `17 cm`, while allowing reverse/turn maneuvers to escape. Can be toggled **ON/OFF** in real time via the Web UI or key `U`.
* **100% Non-Blocking Firmware (`millis()`):** Direction-change deadtime (`12 ms`), fast soft-start PWM ramping (`+35` every `10 ms`), dual-pulse horn `'Y'` (*"tett tett"*: `70 ms ON – 60 ms OFF – 70 ms ON`), gentle PWM buzzer volume (`40/255`), and pulsed brake alerts (`40 ms` every `450 ms`) run without blocking `webSocket.loop()`.
* **Multi-Layer Fail-Safe:** Automatically stops all motors (`'S'`) on browser window `blur` / `visibilitychange`, WebSocket disconnect, or missed `1500 ms` WebSocket heartbeat pings.

---

## System Architecture (IPO)

![IPO Block Diagram](docs/images/diagram_blok_ipo.png)

1. **Input:** Laptop browser sends single-byte movement/horn commands, speed limits (`V100–V255`), and sensor toggles (`U1`/`U0`) over WebSocket port `81`; HC-SR04 measures front obstacle distance via `GPIO 18` & `GPIO 19`.
2. **Process:** ESP32 DevKit evaluates incoming WebSocket commands before and after sensor sampling, enforces the `17 cm` forward auto-brake interlock, computes non-blocking PWM ramps, and manages indicator state machines.
3. **Output:** 2-channel DC motor driver (`GPIO 26, 27, 32, 33`) drives left/right gearbox motors, active buzzer (`GPIO 25`) + dual indicator LEDs (`GPIO 23, 22`) provide audio-visual feedback, and telemetry (`T:<dist>,<spd>,<brake>,<cmd>,<ultra>`) streams back to the Web UI every `120 ms`.

---

## Hardware Components & Pinout

### Bill of Materials
| No | Component | Specification | Role | Qty |
|---:|---|---|---|---:|
| 1 | **ESP32 DevKit** | Dual-Core LX6, Wi-Fi 2.4 GHz, 3.3V Logic | Process | 1 |
| 2 | **Ultrasonic Sensor** | HC-SR04 (5V, 40 kHz) | Input | 1 |
| 3 | **DC Motor Driver** | 2-Channel Dual H-Bridge (`IN1`–`IN4`) | Output Driver | 1 |
| 4 | **DC Gearbox Motors + Wheels** | Left & Right Drive Motors | Output | 2 |
| 5 | **Active Buzzer** | Driven via PWM (`40/255`) | Output | 1 |
| 6 | **Indicator LEDs** | Status & Auto-Brake Indicators | Output | 2 |
| 7 | **Voltage Divider Resistors** | `1kΩ` & `2kΩ` (5V `ECHO` -> 3.33V safe) | Supporting | 2 |
| 8 | **LED Current-Limiting Resistors** | Series protection for LED 1 & LED 2 | Supporting | 2 |
| 9 | **Analog Potentiometer** | Wired to `GPIO 4` (3.3V–GND; inactive in Wi-Fi mode) | Input (Legacy) | 1 |
| 10 | **Caster Wheel, Chassis, Power & Jumpers** | Common Ground (`GND`) shared across all modules | Supporting | 1 set |

### Wiring Schematic & Pin Mapping

![Wiring Diagram](docs/images/diagram_wiring.png)

| Module / Function | Component Pin | ESP32 Pin | Role in Firmware |
|---|---|---|---|
| **Motor A (Left)** | `IN1` / `IN2` | `GPIO 26` / `GPIO 27` | Forward / Reverse PWM (`analogWrite`) |
| **Motor B (Right)** | `IN3` / `IN4` | `GPIO 32` / `GPIO 33` | Reverse / Forward PWM (polarity compensated in code) |
| **HC-SR04** | `TRIG` | `GPIO 18` | `10 µs` ultrasonic trigger pulse |
| **HC-SR04** | `ECHO` | `GPIO 19` | Echo return via `1kΩ` & `2kΩ` voltage divider (`3.33V`) |
| **Active Buzzer** | Signal (`+`) | `GPIO 25` | PWM audio (`BUZZER_VOL_PWM = 40`) |
| **LED Indicator 1 & 2** | Anode (`+`) via resistor | `GPIO 23` / `GPIO 22` | Boot, connection, & auto-brake indicators |
| **Potentiometer** | Wiper (center) | `GPIO 4` (`D4`) | Retained on hardware; disabled in Wi-Fi mode (ADC2 conflict) |
| **Common Ground** | `GND` | `GND` | Shared reference across power, logic, and actuators |

---

## Firmware Flowchart

![Program Flowchart](docs/images/diagram_flowchart.png)

---

## Controls & WebSocket Protocol

### Keyboard Mapping
| Key Input | Command | Action |
|---|---|---|
| `W` or `↑` | `'F'` | Forward straight |
| `S` or `↓` | `'B'` | Reverse straight |
| `A` or `←` | `'L'` | Spin / turn left |
| `D` or `→` | `'R'` | Spin / turn right |
| `W+A` or `↑+←` | `'G'` | Forward-left pivot |
| `W+D` or `↑+→` | `'H'` | Forward-right pivot |
| `S+A` or `↓+←` | `'I'` | Reverse-left pivot |
| `S+D` or `↓+→` | `'J'` | Reverse-right pivot |
| *(All released)* | `'S'` | Stop all motors |
| `Space` or `Y` | `'Y'` | Horn (*"tett tett"*) without interrupting movement |
| `U` | `'U1'` / `'U0'` | Toggle HC-SR04 ultrasonic auto-brake ON / OFF |
| `1` – `5` / Slider | `'V100'` – `'V255'` | Set maximum PWM speed (`120, 155, 190, 225, 255` presets) |

### Telemetry Frame (ESP32 → Browser, every `120 ms`)
```text
T:<distance_cm>,<target_speed>,<auto_brake>,<current_cmd>,<ultrasonic_enabled>
Example: T:24,200,0,F,1
```

---

## Engineering Decisions & Trade-offs

* **Wi-Fi AP + WebSocket over Bluetooth Classic:** Transitioning from `BluetoothSerial` (`~10 m` range, Windows virtual COM port jitter) to ESP32 SoftAP + WebSocket with `WiFi.setSleep(false)` reduced latency to local Wi-Fi round-trip times (`~2–10 ms`) and extended line-of-sight range using only the onboard PCB antenna.
* **Preserving Existing Hardware (`GPIO 4` ADC2 Constraint):** Because ESP32 hardware blocks ADC2 (`GPIO 4`) whenever Wi-Fi is active, speed limiting (`100–255` PWM) was migrated to the WebSocket UI (`V100–V255`) so the physical wiring could remain 100% untouched. *(Moving the potentiometer wiper to an ADC1 pin such as `GPIO 34` or `GPIO 35` would allow hardware pot control alongside Wi-Fi in a future revision.)*
* **Non-Blocking Loop Design:** Replacing `delay()` calls (direction transitions, `200 ms` horn sequences, continuous alarms) with `millis()` state machines and calling `webSocket.loop()` both before and after `pulseIn()` ensures emergency stop commands (`'S'`) are never blocked.

---

## Project Structure

```text
WebCarController/
├── docs/
│   └── images/
│       ├── diagram_blok_ipo.png     # System IPO block diagram
│       ├── diagram_wiring.png       # ESP32 pin wiring & 1k/2k divider diagram
│       └── diagram_flowchart.png    # Firmware execution flowchart
├── src/
│   ├── main.cpp                     # ESP32 firmware (Wi-Fi AP, WebSocket, motor & safety logic)
│   └── web_ui.h                     # Embedded PROGMEM web dashboard served at port 80
├── index.html                       # Standalone local web UI
├── style.css                        # Minimalist neon styling & animations
├── app.js                           # Zero-delay keyboard state machine & starfield canvas
├── start_web.bat / server.ps1       # Optional local server launcher for offline UI testing
├── platformio.ini                   # PlatformIO config (esp32dev + links2004/WebSockets)
├── LICENSE                          # MIT License
└── README.md
```

---

## Getting Started

1. **Clone the repository**
   ```bash
   git clone https://github.com/sleurrrrr/Web-Car-Controller.git
   cd Web-Car-Controller
   ```
2. **Build & Upload with PlatformIO (VS Code)**
   * Open the `WebCarController` folder in **VS Code** with the **PlatformIO IDE** extension installed.
   * PlatformIO will automatically install `links2004/WebSockets @ ^2.4.1`.
   * Connect your ESP32 DevKit via USB and click **PlatformIO: Upload** (or run `pio run -t upload`).
3. **Connect & Drive**
   * On startup, the buzzer & LEDs blink twice (`2x`).
   * Connect your laptop or phone to Wi-Fi SSID: **`mobil remot ngawi`** (Password: **`12345678`**).
   * Open **`http://192.168.4.1`** in your browser—the WebSocket connects automatically (LEDs & buzzer confirm `3x`) and you can drive immediately using **`WASD`** or **Arrow keys**.

---

## Author

**Adil Ferhan Nur**
Informatics Engineering — UIN Maulana Malik Ibrahim Malang
*Built for the Computer System Final Project (2026).*
