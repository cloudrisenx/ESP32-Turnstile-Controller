# ESP32 Turnstile Controller

PlatformIO firmware for an ESP32 board that controls a turnstile or gate. It reads RFID cards and barcodes, sends each scan to a server over MQTT, and pulses a relay when the server accepts the scan. Settings and firmware updates are handled from a web dashboard on the device.

The server decides who gets in. This repository contains the device firmware only. The admin server and the kiosk display that the project is used with are separate and are not in this repository.

The dashboard, serial log and most code comments are in Indonesian.

## Features

- RFID card reading with an MFRC522, including automatic recovery when the reader stops responding
- Barcode or QR scanner on UART2
- Two relay outputs with a 200 ms pulse
- Master card that opens the gate without asking the server
- Second relay pulse after 10 seconds for results marked `"ticket_type": "kids"`
- WiFi with a setup portal (ESP32), or Ethernet with a fallback access point (WT32-ETH01)
- Buzzer with selectable tones (WT32-ETH01)
- Web dashboard for status, relay test, MQTT settings and firmware updates
- Firmware update from this GitHub repository or by uploading a `.bin` file
- Watchdog that restarts the board when the main loop stops

## Repository layout

| Path | Content |
| :--- | :--- |
| `wanaraseta_gate/ESP32main/` | Firmware for a 38-pin ESP32 development board (WiFi) |
| `wanaraseta_gate/WT32main/` | Firmware for the WT32-ETH01 (Ethernet) |
| `wanaraseta_gate/src_mainOTA/` | Installer that downloads one of the other firmwares |
| `wanaraseta_gate/ESP32_test/` | Barcode scanner test. WiFi, MQTT and RFID are compiled out |
| `wanaraseta_gate/WT32_test/` | Early WiFi and OTA test |
| `wanaraseta_gate/include/secrets.example.h` | Template for local credentials |

Installed devices download updates from `wanaraseta_gate/<firmware>/version.txt` and `firmware.bin` on the `main` branch. Do not rename or move these files or folders. The folder name `wanaraseta_gate` and the access point name `Wanara_Gate_Setup` are older names kept so that installed devices keep working.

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

## Hardware

- A 38-pin ESP32 development board, or a WT32-ETH01
- MFRC522 RFID reader. Power it from 3.3 V, not 5 V
- Active-low relay module, one or two channels
- Optional: UART barcode scanner at 9600 baud, 8N1. It must send a carriage return after each code
- Optional: LED (ESP32) or passive buzzer (WT32-ETH01)

### Wiring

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

On the WT32-ETH01 the LAN8720 Ethernet chip uses GPIO 23 (MDC), GPIO 18 (MDIO), GPIO 16 (power) and GPIO 0 (clock).

## Build and flash

You need [PlatformIO](https://platformio.org/), either the VS Code extension or the command line tool.

```bash
git clone https://github.com/cloudrisenx/ESP32-Turnstile-Controller.git
cd ESP32-Turnstile-Controller/wanaraseta_gate
cp include/secrets.example.h include/secrets.h
```

1. Edit `include/secrets.h`.
2. In `platformio.ini`, enable one `src_dir` line. The default is `ESP32main`.
3. Build and flash:

```bash
pio run
pio run --target upload
pio device monitor
```

Every build also copies the result to `<src_dir>/firmware.bin`, which is the file that OTA publishes. Do not commit that file unless you are making a release.

## Configuration

### First-boot defaults

`include/secrets.h` is ignored by Git.

| Define | Meaning |
| :--- | :--- |
| `DEFAULT_AP_PASSWORD` | Password of the setup portal and the fallback access point, 8 to 63 characters |
| `DEFAULT_MQTT_PASS` | MQTT password until one is saved in the dashboard |
| `DEFAULT_RFID_MASTER` | Master card UID in upper-case hex. Empty means no master card |

### Network

**ESP32main:** when no known WiFi network is available, the board opens the access point `Wanara_Gate_Setup`. Connect to it and choose a network. Touch GPIO 4 for 10 seconds to erase the saved network.

**WT32main:** connect an Ethernet cable; the address comes from DHCP. While Ethernet is down, the board opens the access point `WT32_Gate_<client id>`. After 2 minutes without Ethernet the watchdog restarts the board.

### Dashboard

Open the device's IP address in a browser (port 80). The settings are stored in flash and applied after a restart:

- MQTT broker address, port, user, password and client ID
- Device type, `gate` or `kasir` (cashier), which sets the first part of the MQTT topics
- Master card UID
- Firmware folder used for OTA
- Buzzer tones (WT32main only, applied without a restart)

![ESP32main web dashboard with connection status, relay buttons, firmware update and MQTT settings](docs/screenshots/dashboard.png)

*The ESP32main dashboard, rendered from the page in the firmware source with sample values. It was not captured from a device.*

If the client ID is empty or still the default, the last three bytes of the MAC address are added to it, for example `gate_esp32_01_A1B2C3`.

## MQTT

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

## Known limits

- Scans made while the broker is unreachable are lost. Only the master card works offline.
- A result is not matched to a scan. Any `valid` message on the result topic opens the gate.
- The `kasir` device type changes only the topics. A `valid` result still pulses relay 1.
- On ESP32main, scanning starts only after WiFi connects or the setup portal times out.
- `WT32_test` cannot update from GitHub because it looks for files that do not exist.
- There are no automated tests. CI only checks that every firmware compiles.

## Security and safety

- **The dashboard has no login.** Anyone who can reach port 80 can open the gate, read the MQTT password, change the settings and install firmware. Keep the device on a separate, trusted network and never expose it to the internet.
- MQTT traffic is not encrypted. Give each device its own broker account and restrict it to its own topics.
- OTA uses HTTPS but does not verify the server certificate, and firmware is not signed.
- Values from `secrets.h` can be read from `firmware.bin`. Do not reuse those passwords, and set the real values for each device in the dashboard.
- Card UIDs can be copied. Treat the master card as a convenience, not as strong authentication.
- The relay pins are configured at the end of startup. Check how your relay module and gate behave during power-up and reset before use.
- This firmware is not a certified safety device. The turnstile needs its own emergency release that works without the controller, the network or power.

## POS and admin system

A point-of-sale system that works with this controller exists, but it is not part of this repository. The separate admin panel covers members, guests, top-ups and scan logs.

For information, contact RisenX at <https://risenx.my.id> or on Instagram at <https://www.instagram.com/risenx__/>.

## License

No license has been chosen yet.
