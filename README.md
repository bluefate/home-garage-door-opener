# Home Garage Door: HomeKit branch

Control a garage door from the Apple Home app with an ESP8266 (NodeMCU), a relay and a magnetic door sensor.

> **Status: unfinished.** This branch holds the HomeKit rewrite exactly as it was left. It sets up a HomeKit garage door opener accessory and drives the relay, door sensor and LEDs, but the door-state handling was still being debugged and the code was never finished. For the version that ran the garage, see the HTTP API controller on `main`.

## Firmware layout

```
firmware/GarageDoorOpener/
  GarageDoorOpener.ino   settings (Wi-Fi, OTA, pairing code), setup and main loop, serial test commands
  GarageDoor.cpp/.h      HomeKit accessory: garage door opener service and door-state logic
  Control.h              relay pulse and reed-sensor polling
  LEDControl.h           blue / green / red status LEDs
  WiFiFunctions.h        Wi-Fi connection
  OTAUpdate.h            over-the-air updates (ArduinoOTA)
  IdentifyAccessory.*    accessory information and the HomeKit "Identify" blink
```

## Hardware

| Part | NodeMCU pin |
|------|-------------|
| Relay module `IN` (bridges the opener's wall-button terminals) | `D6` |
| Magnetic reed switch (door sensor), other leg to `GND` | `D5` (internal pull-up, no resistor needed) |
| Green LED (with resistor to `GND`) | `D1` |
| Red LED (with resistor to `GND`), lights while the relay is active | `D2` |
| Blue status LED | built-in LED |
| Relay `VCC` / `GND` | `VIN` (5 V) / `GND` |

> **Safety:** the relay only bridges the low-voltage wall-button circuit. Never connect it to mains power.

## Building

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and the **esp8266** board package (Boards Manager URL `http://arduino.esp8266.com/stable/package_esp8266com_index.json`).
2. Install the [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266) library by Mixiaoxiao.
3. Edit the settings at the top of `firmware/GarageDoorOpener/GarageDoorOpener.ino`:
   ```cpp
   const char* WIFI_SSID = "your-wifi-name";
   const char* WIFI_PASSWORD = "your-wifi-password";
   const char* otaHostname = "My Garage Door";
   const char* otaPassword = "303-03-303";   // change this
   char pairing_Code[] = "303-03-303";       // HomeKit setup code, format XXX-XX-XXX: change this
   ```
4. Upload, then in the Home app choose **Add Accessory → More options** and enter the pairing code.

## Serial commands (115200 baud)

| Command | Action |
|---------|--------|
| `test` | Flash the blue, red and green LEDs |
| `relay` | Pulse the relay once |
| `reset` | Clear the HomeKit pairing and restart |

## License

[MIT](LICENSE)
