# Home Garage Door Opener: HomeKit

Open and close your garage door from the Apple **Home** app, and see whether it's open, closed or moving.

A NodeMCU (ESP8266) board and a relay act as a second **wall button** for your garage door opener, and two magnetic reed switches tell the board where the door is. The board joins your home Wi-Fi and shows up in the Home app as a garage door:

- **Tap to open or close.** The relay closes the contact across the opener's wall-button terminals for about a second, exactly like pressing the button.
- **Live status.** The Home app shows **Closed**, **Opening**, **Open** or **Closing** from the sensors, also when the door is moved with the wall button or a remote. It works with Siri, automations and the Home app away from home (through a home hub such as an Apple TV or HomePod).

> **Status: untested.** This version has not been tried on hardware yet; I will test it as time permits. Until then, try it on the bench first (see [Test it](#test-it)) before connecting it to the opener. For the simpler HTTP API version, see the `main` branch.

```
 Home app  ──Wi-Fi (HomeKit)──>  NodeMCU  ──D6──>  Relay  ──>  Opener wall-button terminals
                                    ^
                     D5: door closed sensor (bottom)
                     D7: door open sensor (top)
```

## How it knows where the door is

| Closed sensor (bottom) | Open sensor (top) | Door state |
|---|---|---|
| made | — | Closed |
| — | made | Open |
| — | — | Opening (it left the closed sensor) or Closing (it left the open sensor) |
| made | made | Problem: check the sensors |

A reed switch is "made" when its magnet is next to it.

## Status lights

| Light | Meaning |
|---|---|
| Green, solid | Working: door open or closed |
| Green, flashing | Door opening or closing |
| Red, flashing | Problem: both sensors made, door didn't move after a button press, door didn't reach a sensor within 30 seconds, or no Wi-Fi |
| Blue (on the board), blinking | "Identify" from the Home app |

A problem also shows in the Home app as an obstruction. It clears when a sensor changes or on the next open or close.

## What you need

- NodeMCU ESP8266 development board (ESP-12E, "NodeMCU 1.0")
- 1-channel 5 V relay module (for example Songle SRD-05VDC-SL-C on a breakout board)
- 2 magnetic reed switches (door/window contact sensors, normally open), with their magnets
- 1 green and 1 red 5 mm LED, and 2 × 220 Ω resistors
- Breadboard and jumper wires
- Wire to reach the opener's wall-button terminals and both sensors
- Micro-USB cable and a 5 V USB power supply

## Wiring

![Breadboard wiring](docs/wiring/garage-door-homekit_breadboard.png)

| Wire | From | To |
|------|------|----|
| Blue | NodeMCU `GND` | Relay `GND` |
| Purple | NodeMCU `D6` (GPIO12) | Relay `IN` |
| Black | NodeMCU `VIN` (5 V from USB) | Relay `VCC` |
| Black | Relay `NO` | Opener wall-button terminal |
| Green | Relay `COM` | Opener wall-button terminal |
| Yellow | NodeMCU `D5` (GPIO14) | Door closed sensor (bottom) |
| Orange | NodeMCU `D7` (GPIO13) | Door open sensor (top) |
| Green | NodeMCU `D1` (GPIO5) | Green LED long leg |
| Red | NodeMCU `D2` (GPIO4) | Red LED long leg |
| Black | NodeMCU `GND` (next to `D5`) | Top `GND` rail |
| Black (×2) | Other lead of both sensors | Top `GND` rail |
| Black | NodeMCU `GND` (power-pin side) | Bottom `GND` rail |
| Black (×2) | Lower end of each 220 Ω resistor | Bottom `GND` rail |

- **LEDs on the breadboard:** both LEDs plug in just past the NodeMCU's `D0` end, in the same half as the `D` pins. Each LED's short leg shares a column with a 220 Ω resistor, which stands across the centre gap into the other half. From there a short black jumper goes to the bottom `GND` rail.

- Connect the relay's `NO` and `COM` to the **same two terminals your wall button uses**, alongside the wall button's own wires, so the wall button keeps working. Go by the labels printed on your relay module.
- The reed switches need no resistors: the board's internal pull-ups are used. Either lead can go to `GND`.
- **Mounting the sensors:** fix each reed switch to the door track or frame and its magnet to the door, so the magnet sits within about 1 cm of the switch when the door is fully closed (bottom sensor) or fully open (top sensor).
- Pins and timings are set in `firmware/GarageDoorOpener/Config.h` if you wire it differently.

![Schematic](docs/wiring/garage-door-homekit_schematic.png)

The Fritzing sketch is [`docs/wiring/garage-door-homekit.fzz`](docs/wiring/garage-door-homekit.fzz) (Fritzing 0.9.5; all the parts are included in the file).

The HomeKit test build on the bench:

<img src="docs/images/homekit-board.jpg" alt="NodeMCU on the breadboard with the green and red status LEDs" width="640">

> **Safety:** the relay only bridges the low-voltage wall-button circuit, just like pressing the button. Never connect it to mains power.

## Set up and run

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **File → Preferences → Additional Boards Manager URLs** add
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`.
   Then install **esp8266** in **Tools → Board → Boards Manager**.
3. Install the HomeKit library: download [Arduino-HomeKit-ESP8266](https://github.com/Mixiaoxiao/Arduino-HomeKit-ESP8266) by Mixiaoxiao as a ZIP and add it with **Sketch → Include Library → Add .ZIP Library**.
4. If your computer doesn't see the board when you plug it in, install the
   [CP210x USB-to-UART driver](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).
5. Copy `firmware/GarageDoorOpener/secrets.example.h` to `secrets.h` in the same folder and fill in:
   - your Wi-Fi name and password (the ESP8266 only uses 2.4 GHz Wi-Fi),
   - a password for over-the-air updates,
   - your own HomeKit setup code, format `XXX-XX-XXX`.

   `secrets.h` is ignored by git.
6. Open `firmware/GarageDoorOpener/GarageDoorOpener.ino` and select the board **NodeMCU 1.0 (ESP-12E Module)** and its port. In the **Tools** menu set **CPU Frequency: 160 MHz**, as the HomeKit library recommends. Then click **Upload**.
7. Open the Serial Monitor at **115200 baud**. You should see the Wi-Fi connection with the IP address, `[OTA] Ready`, `[HomeKit] Ready to pair` and the door status.
8. On your iPhone, open the **Home** app and tap **+ → Add Accessory → More options…**. Pick **Garage Door**, confirm adding an uncertified accessory, and enter your setup code.

After the first upload you can update over Wi-Fi: in the Arduino IDE pick the network port **garage-door** and enter the OTA password.

## Test it

Test on the bench first, with the relay **not** connected to the opener:

1. Type `status` in the Serial Monitor. It shows the door state and whether each sensor is made.
2. Hold a magnet at the closed sensor: the door shows **Closed** and the green light is solid.
3. Take the magnet away: **Opening**, green flashing.
4. Hold a magnet at the open sensor: **Open**, green solid.
5. Hold magnets at both sensors: red flashing.
6. Leave both sensors open for 30 seconds: red flashing.
7. In the Home app, tap the door: the relay clicks and the app shows Opening or Closing. Then move the magnets to finish the "trip".

When that all works, connect the relay to the opener and mount the sensors.

### Serial commands (115200 baud)

| Command | Action |
|---------|--------|
| `status` | Show the door state, both sensors, the current problem and Wi-Fi |
| `test` | Flash the green, red and blue lights |
| `relay` | Press the button once |
| `reset` | Forget all HomeKit pairings and restart (to pair again) |

## Troubleshooting

- **Red flashing, "both sensors are made":** a magnet is near both switches, or a sensor wire is shorted to `GND`.
- **Red flashing, "door did not reach a sensor in time":** the door stopped part way, or the sensor it was heading to isn't made (check the magnet gap). If your door takes longer than 30 seconds, raise `TRAVEL_TIMEOUT_MS` in `Config.h`.
- **Red flashing, "door did not open" or "door did not close":** the relay clicked but the door didn't move. Check the wires to the opener, and that the opener isn't locked.
- **Can't add it in the Home app:** check the setup code in `secrets.h`, make sure the phone is on the same Wi-Fi, and use `reset` if it was paired before.

## Security

HomeKit pairing is encrypted and only paired Apple devices can control the door, so this version is safer than the plain HTTP version on `main`. Still:

- Choose your own HomeKit setup code and OTA password; don't keep the examples.
- Keep `secrets.h` out of git (it's in `.gitignore`).
- For remote access, use an Apple home hub rather than opening ports on your router.

## License

[MIT](LICENSE)
