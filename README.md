# ESP8266 AC Web Controller

Control your air conditioner using an ESP8266 (NodeMCU) over Wi‑Fi. The device exposes a simple web interface to power ON/OFF, adjust temperature, toggle the front panel display/backlight, and select IR protocol/model. It sends a single IR frame per action to avoid duplicate commands.

- Wi‑Fi AP: `AC-Controller` / `12345678`
- Web UI: `http://192.168.4.1`
- IR Library: IRremoteESP8266 (`IRac`)
- IR LED Pin: NodeMCU `D2` (GPIO4)

## Table of Contents
- [Features](#features)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [Bill of Materials](#bill-of-materials)
- [Firmware Setup](#firmware-setup)
- [Configuration](#configuration)
- [Usage](#usage)
- [Web API](#web-api)
- [Troubleshooting](#troubleshooting)
- [Project Structure](#project-structure)
- [Credits](#credits)
- [License](#license)

## Features
- Power ON/OFF button explicitly toggles the AC power bit
- Temperature increment/decrement (range 16–30 °C)
- Display/Panel backlight toggle (when supported by protocol)
- Protocol and model selection (includes Galanz variants)
- Single IR transmit per action; no auto-repeats
- Simple, responsive web UI served directly from the ESP8266

## Hardware
- Board: ESP8266 NodeMCU (ESP-12E/ESP-12F)
- IR LED driven via a transistor from `D2` (GPIO4)
- Power: 5V USB for NodeMCU; IR LED current-limited per your circuit

> The sketch uses `kIrLed = 4` (GPIO4 / D2) as the IR output.

## Wiring
Basic NPN transistor driver for the IR LED (recommended):

- NodeMCU `D2` (GPIO4) → 220 Ω resistor → NPN transistor base
- Transistor emitter → GND
- Transistor collector → IR LED cathode (−)
- IR LED anode (+) → series resistor (e.g., 100 Ω) → 5V (or 3.3V depending on LED and desired current)
- Common ground between NodeMCU and LED supply

Ensure you respect the IR LED forward current; do not drive the LED directly from the ESP8266 pin.

## Bill of Materials
- 1× ESP8266 NodeMCU board
- 1× IR LED (940 nm typical)
- 1× NPN transistor (e.g., 2N2222, S8050, BC547)
- 2× resistors (e.g., 220 Ω for base, 100 Ω for LED; adjust as needed)
- Wires, breadboard or PCB as preferred

## Firmware Setup
1. Install Arduino IDE and the ESP8266 core via Boards Manager
2. Install library: `IRremoteESP8266` (latest version)
3. Open `AcRemoteNodeMCU.ino`
4. Select Board: NodeMCU 1.0 (ESP-12E Module)
5. Flash the sketch to your ESP8266

## Configuration
Default Wi‑Fi AP credentials and IR pin are defined in the sketch:

- SSID: `AC-Controller`
- Password: `12345678`
- IR LED pin: `D2` (GPIO4)

You can change these in `AcRemoteNodeMCU.ino`:

```cpp
const char* AP_SSID     = "AC-Controller";
const char* AP_PASSWORD = "12345678";  // >= 8 chars
const uint16_t kIrLed   = 4;            // NodeMCU D2 = GPIO4
```

## Usage
1. Power the NodeMCU; it creates an AP named `AC-Controller`
2. Connect to the AP using password `12345678`
3. Open `http://192.168.4.1` in your browser
4. Use the UI to:
   - Toggle Power ON/OFF
   - Adjust temperature with − / +
   - Toggle Display (panel light) when supported
   - Select the IR protocol and model, then apply

### Web Control System (Screenshot)
![Web UI](Pictures/Web.png)

### Hardware Photos
![Device Picture 1](Pictures/device%20picture1.jpg)

![Device Picture 2](Pictures/device%20picture2.jpg)

![Device Picture 3](Pictures/device%20picture3.jpg)

![Device Picture 4](Pictures/device%20picture4.jpg)

![Device Picture 5](Pictures/device%20picture5.jpg)

## Web API
Base URL: `http://192.168.4.1`

- GET `/state`
  - Response JSON:
    ```json
    {
      "temp": 24,
      "proto": "WHIRLPOOL_AC",
      "model": 1,
      "power": true,
      "display": true
    }
    ```

- POST `/temp?delta=±1`
  - Adjust temperature by +1 or −1 within [16, 30]
  - Returns updated state JSON

- POST `/power/toggle`
  - Toggles power bit explicitly
  - Returns updated state JSON

- POST `/display?on=1|0`
  - Sets display/backlight on (1) or off (0)
  - Returns updated state JSON

- POST `/setproto`
  - Content-Type: `application/x-www-form-urlencoded`
  - Body: `proto=NAME&model=N`
  - Immediately re-sends AC state using selected protocol/model
  - Returns updated state JSON

### Notes on protocols
- Different AC brands implement different options (e.g., display/backlight). If a feature appears ineffective, it may not be supported by the selected protocol/model.
- Galanz variants are included; try alternatives if your unit doesn’t respond.

## Troubleshooting
- No IR response:
  - Verify IR LED orientation and current-limiting resistor
  - Check transistor wiring and common ground
  - Confirm the `kIrLed` pin is D2/GPIO4
  - Try a different protocol/model
- Web UI not loading:
  - Ensure you are connected to `AC-Controller` AP
  - Use `http://192.168.4.1` (not HTTPS)
- Temperature doesn’t stick:
  - Ensure AC is powered ON; temp changes only transmit when powered
- Display toggle ineffective:
  - Not all protocols support panel light control

## Project Structure
- `AcRemoteNodeMCU.ino` — Main firmware (web server + IR control)
- `LICENSE` — MIT license
- `README.md` — This document
- `Pictures/` — Photos and UI screenshots referenced in README

## Credits
- Built using `IRremoteESP8266` (`IRac`) — thanks to the library authors and contributors

## License
MIT — see `LICENSE`.

© 2025 Pappuraj Bhottacharjee — `me@pappuraj.com` — [LinkedIn](https://linkedin.com/in/pappuraj)
