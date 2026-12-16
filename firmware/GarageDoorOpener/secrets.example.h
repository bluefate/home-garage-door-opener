// Copy this file to secrets.h (same folder) and fill in your own values.
// secrets.h is ignored by git, so your credentials never get committed.
#pragma once

// Home Wi-Fi network the garage controller joins (2.4 GHz)
#define WIFI_SSID     "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"

// Password for over-the-air (OTA) updates from the Arduino IDE
#define OTA_PASSWORD  "your-ota-password"

// HomeKit setup code you type into the Home app, format XXX-XX-XXX.
// Pick your own. Apple rejects simple codes such as 111-11-111 or 123-45-678.
#define HOMEKIT_SETUP_CODE "101-01-101"
