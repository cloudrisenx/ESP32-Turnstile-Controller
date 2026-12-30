<div align="center">
  <img src="docs/icon.svg" alt="ESP32 Turnstile Controller icon" width="96">
  <h1>ESP32 Turnstile Controller</h1>
  <p><strong>Firmware that opens a turnstile when your server accepts a card or barcode.</strong></p>
  <p>It reads RFID cards and barcodes, asks your server over MQTT, and has its own web dashboard for settings and updates.</p>

  <p>
    <img src="https://img.shields.io/badge/boards-ESP32%20%7C%20WT32--ETH01-c78500?style=flat-square&logo=espressif&logoColor=white" alt="Boards: ESP32 and WT32-ETH01">
    <img src="https://img.shields.io/badge/built%20with-PlatformIO-333?style=flat-square&logo=platformio&logoColor=white" alt="Built with PlatformIO">
    <a href="https://github.com/cloudrisenx/ESP32-Turnstile-Controller/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/cloudrisenx/ESP32-Turnstile-Controller/build.yml?branch=main&style=flat-square&label=build" alt="Build status"></a>
  </p>

  <p>
    <a href="#screenshots">Screenshots</a> ·
    <a href="#wiring">Wiring</a> ·
    <a href="#installation">Installation</a> ·
    <a href="#mqtt">MQTT</a> ·
    <a href="#security-and-safety">Security</a>
  </p>
</div>

<p align="center">
  <img src="docs/screenshots/dashboard-esp32main.png" alt="ESP32main dashboard: uptime, reader and scanner status, WiFi and MQTT connection, and buttons that open the gates" width="100%">
</p>

<p align="center"><em>The ESP32main dashboard, rendered from the page in the firmware source with sample values. It was not captured from a device.</em></p>

## Why this controller

**The server decides who gets in.** The board at the gate only reads, asks and opens, so the rules can change on the server without new firmware. This repository contains the device firmware only. The admin server and the kiosk display that the project is used with are separate and are not in this repository.

Two boards are supported:

| | ESP32main | WT32main |
| --- | --- | --- |
| Board | 38-pin ESP32 development board | WT32-ETH01 |
| Network | WiFi | Ethernet |
| Without a known network | Opens a setup portal | Opens a fallback access point |
| Signal on a scan | LED | Buzzer with selectable tones |
| Reset of the network settings | Touch pad, 10 seconds | Not needed, the address comes from DHCP |

## Table of contents

- [Why this controller](#why-this-controller)
- [Features](#features)
- [Screenshots](#screenshots)
- [How it works](#how-it-works)
- [Hardware](#hardware)
- [Installation](#installation)
- [Usage](#usage)
- [Firmware updates](#firmware-updates)
- [Notes](#notes)
- [License](#license)
- [Acknowledgements](#acknowledgements)

## Features

**At the gate**
- **RFID cards:** read with an MFRC522, with automatic recovery when the reader stops responding.
- **Barcodes and QR codes:** from a scanner on UART2.
- **Two relay outputs:** each with a 200 ms pulse.
- **Master card:** opens the gate without asking the server.
- **Kids tickets:** a second relay pulse after 10 seconds for results marked `"ticket_type": "kids"`.

**On the device**
- **Web dashboard:** status, relay test, MQTT settings and firmware updates.
- **Firmware updates:** from this GitHub repository, or by uploading a `.bin` file.
- **Watchdog:** restarts the board when the main loop stops.

## Screenshots

These pictures are also rendered from the pages in the firmware source with sample values, not captured from devices.

<p align="center">
  <img src="docs/screenshots/settings-esp32main.png" alt="ESP32main settings, rendered with sample values: master card and MQTT broker" width="49%">
  <img src="docs/screenshots/settings-wt32main.png" alt="WT32main settings, rendered with sample values: master card, MQTT broker and buzzer tones" width="49%">
</p>

<p align="center">
  <img src="docs/screenshots/phone-esp32main.png" alt="ESP32main dashboard at phone width, rendered with sample values" width="32%">
  <img src="docs/screenshots/phone-wt32main.png" alt="WT32main dashboard at phone width with Ethernet status, rendered with sample values" width="32%">
  <img src="docs/screenshots/phone-wt32main-settings.png" alt="WT32main MQTT and buzzer settings at phone width, rendered with sample values" width="32%">
</p>

## How it works

```mermaid
sequenceDiagram
    participant Card as Card or barcode
    participant Device as ESP32 controller
    participant Broker as MQTT broker
    participant Server as Admin server (separate)
    participant Gate as Turnstile

    Card->>Device: Scan
    alt Master card
        Device->>Gate: Pulse relay 1
    else Any other scan
        Device->>Broker: Publish gate/CLIENT_ID/scan/in
        Broker->>Server: Deliver scan
        Server->>Broker: Publish gate/CLIENT_ID/result
        Broker->>Device: Deliver result
        alt status is valid
            Device->>Gate: Pulse relay 1
        else status is invalid
            Note over Device: Relay stays off
        end
    end
```

If the broker is not connected, the scan is dropped. It is not stored or sent later.

### MQTT

The firmware uses plain MQTT, by default on port 1883. It has been used with EMQX.

| Topic | Direction | Purpose |
| :--- | :--- | :--- |
| `<device type>/<client id>/scan/in` | Device to server | Card or barcode scan |
| `<device type>/<client id>/result` | Server to device | Decision for a scan |
| `<device type>/<client id>/command` | Server to device | Remote command |

Scan payloads:

```json
{"rfid": "A1B2C3D4", "device_id": "gate_esp32_01_A1B2C3"}
```

```json
{"barcode": "1234567890", "device_id": "gate_esp32_01_A1B2C3"}
```

Result payload:

```json
{"status": "valid", "message": "Welcome", "ticket_type": "kids"}
```

`status` is `valid` or `invalid`. Any other value is ignored. `message` is written to the serial log. `ticket_type` is optional; `kids` pulses relay 1 again 10 seconds after the first pulse.

Command payload:

```json
{"command": "open_gate"}
```

| Command | Effect |
| :--- | :--- |
| `open_gate` | Pulse relay 1 |
| `open_gate_2` | Pulse relay 2 |
| `reboot` | Restart the board |

Do not publish results or commands as retained messages. The broker would deliver them again on every reconnect and open the gate.

## Hardware

- A 38-pin ESP32 development board, or a WT32-ETH01
- MFRC522 RFID reader. Power it from 3.3 V, not 5 V
- Active-low relay module, one or two channels
- Optional: UART barcode scanner at 9600 baud, 8N1. It must send a carriage return after each code
- Optional: LED (ESP32) or passive buzzer (WT32-ETH01)

### Wiring

The diagrams and the table follow the pin definitions in each `main.cpp`. Go by the GPIO numbers: the drawings do not show where the pins sit on the board.

<p align="center">
  <img src="docs/wiring-esp32main.svg" alt="Wiring of ESP32main: RFID reader, barcode scanner, relay module, LED and touch pad. The pins are in the table below." width="600">
</p>

<p align="center">
  <img src="docs/wiring-wt32main.svg" alt="Wiring of WT32main: RFID reader, barcode scanner, relay module and buzzer. The pins are in the table below." width="600">
</p>

| Signal | ESP32main | WT32main |
| :--- | :--- | :--- |
| Relay 1 (gate) | GPIO 2 | GPIO 2 |
| Relay 2 (alarm or auxiliary) | GPIO 27 | GPIO 5 |
| RFID SS (SDA) | GPIO 5 | GPIO 12 |
| RFID RST | GPIO 22 | GPIO 4 |
| RFID SCK | GPIO 18 | GPIO 14 |
| RFID MISO | GPIO 19 | GPIO 35 |
| RFID MOSI | GPIO 23 | GPIO 15 |
| Barcode RX (from scanner TX) | GPIO 16 | GPIO 39 |
| Barcode TX (to scanner RX) | GPIO 17 | GPIO 32 |
| RFID LED | GPIO 26 | - |
| Buzzer | - | GPIO 33 |
| WiFi reset touch pad | GPIO 4 | - |

- Connect the output of relay 1 to the open input of the turnstile.
- Power the relay module and the scanner as their own manuals say, and connect all grounds.
- Put a resistor in series with the LED.

On the WT32-ETH01 the LAN8720 Ethernet chip uses GPIO 23 (MDC), GPIO 18 (MDIO), GPIO 16 (power) and GPIO 0 (clock).

## Installation

You need [PlatformIO](https://platformio.org/), either the VS Code extension or the command line tool.

1. Get the code and make the file with your own passwords:

   ```bash
   git clone https://github.com/cloudrisenx/ESP32-Turnstile-Controller.git
   cd ESP32-Turnstile-Controller/wanaraseta_gate
   cp include/secrets.example.h include/secrets.h
   ```

2. Edit `include/secrets.h`. See [First-boot defaults](#first-boot-defaults).
3. In `platformio.ini`, enable one `src_dir` line. The default is `ESP32main`.
4. Build, flash and watch the serial log:

   ```bash
   pio run
   pio run --target upload
   pio device monitor
   ```

5. Connect the board to your network. See [Network](#network).
6. Open the device's IP address in a browser and enter the address of your MQTT broker.

Every build also copies the result to `<src_dir>/firmware.bin`, which is the file that OTA publishes. Do not commit that file unless you are making a release.

### Configuration

#### First-boot defaults

`include/secrets.h` is ignored by Git.

| Define | Meaning |
| :--- | :--- |
| `DEFAULT_AP_PASSWORD` | Password of the setup portal and the fallback access point, 8 to 63 characters |
| `DEFAULT_MQTT_PASS` | MQTT password until one is saved in the dashboard |
| `DEFAULT_RFID_MASTER` | Master card UID in upper-case hex. Empty means no master card |

#### Network

**ESP32main:** when no known WiFi network is available, the board opens the access point `Wanara_Gate_Setup`. Connect to it and choose a network. Touch GPIO 4 for 10 seconds to erase the saved network.

**WT32main:** connect an Ethernet cable; the address comes from DHCP. While Ethernet is down, the board opens the access point `WT32_Gate_<client id>`. After 2 minutes without Ethernet the watchdog restarts the board.

#### Dashboard

Open the device's IP address in a browser (port 80). The settings are stored in flash and applied after a restart:

- MQTT broker address, port, user, password and client ID
- Device type, `gate` or `kasir` (cashier), which sets the first part of the MQTT topics
- Master card UID
- Firmware folder used for OTA
- Buzzer tones (WT32main only, applied without a restart)

If the client ID is empty or still the default, the last three bytes of the MAC address are added to it, for example `gate_esp32_01_A1B2C3`.

## Usage

The dashboard, serial log and most code comments are in Indonesian. The names in bold are the labels in the dashboard.

| To… | Do this |
| --- | --- |
| **Test the gate** | Click **Buka Gerbang 1** (Open gate 1). |
| **Set the master card** | Scan a card, copy its UID from **UID Terakhir** (Last UID) to **UID Kartu Master**, and save. |
| **Change the WiFi network (ESP32main)** | Click **Lupakan WiFi** (Forget WiFi), or touch GPIO 4 for 10 seconds. Then use the setup portal. |
| **Choose the sounds (WT32main)** | Set the tones under **Nada Buzzer** (Buzzer tones). |
| **Update the firmware** | Click **Cek Update GitHub Sekarang** (Check GitHub for updates now), or upload a `.bin` file. |
| **Open the gate from the server** | Publish `{"command": "open_gate"}`. See [MQTT](#mqtt). |

## Firmware updates

The dashboard compares the version in the firmware with `version.txt` in the selected folder on GitHub:

```text
https://raw.githubusercontent.com/cloudrisenx/ESP32-Turnstile-Controller/main/wanaraseta_gate/<folder>/version.txt
https://raw.githubusercontent.com/cloudrisenx/ESP32-Turnstile-Controller/main/wanaraseta_gate/<folder>/firmware.bin
```

Firmware 3.12 and older uses the former repository name, `wanaraseta_gate`, in these addresses. GitHub still serves them, as long as no new repository takes that name.

If the two versions differ, in either direction, the device installs `firmware.bin`. ESP32main and WT32main check only when someone starts the check from the dashboard. A `.bin` file can also be uploaded there.

The folder setting must match the board. The device does not check this before installing.

To publish a release:

1. Change `APP_VERSION` in `main.cpp`.
2. Build with your release `secrets.h`. Devices that use a first-boot default get the value from this build.
3. Write the same version to `version.txt`.
4. Commit `main.cpp`, `firmware.bin` and `version.txt` together.

A fork must change `GITHUB_USER` and `GITHUB_REPO` in each `main.cpp`, or its devices will install the firmware from this repository.

### Repository layout

| Path | Content |
| :--- | :--- |
| `wanaraseta_gate/ESP32main/` | Firmware for a 38-pin ESP32 development board (WiFi) |
| `wanaraseta_gate/WT32main/` | Firmware for the WT32-ETH01 (Ethernet) |
| `wanaraseta_gate/src_mainOTA/` | Installer that downloads one of the other firmwares |
| `wanaraseta_gate/ESP32_test/` | Barcode scanner test. WiFi, MQTT and RFID are compiled out |
| `wanaraseta_gate/WT32_test/` | Early WiFi and OTA test |
| `wanaraseta_gate/include/secrets.example.h` | Template for local credentials |

Installed devices download updates from `wanaraseta_gate/<firmware>/version.txt` and `firmware.bin` on the `main` branch. Do not rename or move these files or folders. The folder name `wanaraseta_gate` and the access point name `Wanara_Gate_Setup` are older names kept so that installed devices keep working.

## Notes

### Known limits

- Scans made while the broker is unreachable are lost. Only the master card works offline.
- A result is not matched to a scan. Any `valid` message on the result topic opens the gate.
- The `kasir` device type changes only the topics. A `valid` result still pulses relay 1.
- On ESP32main, scanning starts only after WiFi connects or the setup portal times out.
- `WT32_test` cannot update from GitHub because it looks for files that do not exist.
- There are no automated tests. CI only checks that every firmware compiles.

### Security and safety

- **The dashboard has no login.** Anyone who can reach port 80 can open the gate, read the MQTT password, change the settings and install firmware. Keep the device on a separate, trusted network and never expose it to the internet.
- MQTT traffic is not encrypted. Give each device its own broker account and restrict it to its own topics.
- OTA uses HTTPS but does not verify the server certificate, and firmware is not signed.
- Values from `secrets.h` can be read from `firmware.bin`. Do not reuse those passwords, and set the real values for each device in the dashboard.
- Card UIDs can be copied. Treat the master card as a convenience, not as strong authentication.
- The relay pins are configured at the end of startup. Check how your relay module and gate behave during power-up and reset before use.
- This firmware is not a certified safety device. The turnstile needs its own emergency release that works without the controller, the network or power.

### POS and admin system

A point-of-sale system that works with this controller exists, but it is not part of this repository. The separate admin panel covers members, guests, top-ups and scan logs.

For information, contact RisenX at <https://risenx.my.id> or on Instagram at <https://www.instagram.com/risenx__/>.

## License

No license has been chosen yet.

## Acknowledgements

- [WiFiManager](https://github.com/tzapu/WiFiManager) for the setup portal.
- [PubSubClient](https://github.com/knolleary/pubsubclient) for MQTT and [ArduinoJson](https://github.com/bblanchon/ArduinoJson) for the messages.
- [MFRC522](https://github.com/miguelbalboa/rfid) for the card reader.
- [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32), built with PlatformIO.
- Fonts in the dashboard: Outfit and JetBrains Mono.
