#pragma once

// Copy this file to include/secrets.h (git-ignored) and edit the values.
// They are first-boot defaults: settings saved from the dashboard take priority.
// They end up in plain text inside firmware.bin. A firmware.bin that is
// published for OTA makes them public.

// Password of the WiFi setup portal and fallback access point (8 to 63 characters)
#define DEFAULT_AP_PASSWORD "change-me-please"

// MQTT broker password
#define DEFAULT_MQTT_PASS   ""

// UID of the master card in upper-case hex without separators.
// This card opens the gate without asking the server. Empty = no master card.
#define DEFAULT_RFID_MASTER ""
