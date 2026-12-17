# Home Garage Door Opener

Open and close your garage door from your phone.

A NodeMCU (ESP8266) board and a relay act as a second **wall button** for your garage door opener. The board joins your home Wi-Fi and runs a small HTTP API. When a phone app on the same network sends it a request, the relay closes the contact across the opener's wall-button terminals for two seconds, exactly like pressing the button in the garage. The opener then does what it always does when the button is pressed: it opens a closed door, closes an open one, or stops a moving one.

Any app that can send an HTTP request works, for example **Actions - HTTP Request sender** on iPhone, Apple Shortcuts, Postman, or `curl`.

```
 Phone app  ──Wi-Fi──>  NodeMCU (HTTP API, port 8043)  ──D7──>  Relay  ──>  Opener wall-button terminals
```

## What you need

- NodeMCU ESP8266 development board (ESP-12E, "NodeMCU 1.0")
- 1-channel 5 V relay module (for example Songle SRD-05VDC-SL-C on a breakout board)
- Breadboard and three jumper wires
- Two wires long enough to reach the opener's wall-button terminals
- Micro-USB cable and a 5 V USB power supply

## Wiring

![Breadboard wiring](docs/wiring/garage-door-http_breadboard.png)

| Wire | From | To |
|------|------|----|
| Blue | NodeMCU `GND` | Relay `GND` |
| Purple | NodeMCU `D7` (GPIO13) | Relay `IN` |
| Black | NodeMCU `VIN` (5 V from USB) | Relay `VCC` |
| Black | Relay `NO` | Opener wall-button terminal |
| Green | Relay `COM` | Opener wall-button terminal |

Connect the relay's `NO` and `COM` to the **same two terminals your wall button uses**, alongside the wall button's own wires, so the wall button keeps working. The header order and labels differ between relay modules, so go by the labels printed on yours.

![Schematic](docs/wiring/garage-door-http_schematic.png)

The Fritzing sketch is [`docs/wiring/garage-door-http.fzz`](docs/wiring/garage-door-http.fzz) (Fritzing 0.9.5; the NodeMCU, relay module and opener parts are included in the file).

The original build:

<p>
  <img src="docs/images/board-photo.jpg" alt="NodeMCU on the breadboard with the relay wires" width="440">
  <img src="docs/images/relay-photo.jpg" alt="Relay module with the wires to the opener" width="440">
</p>

> **Safety:** the relay only bridges the low-voltage wall-button circuit, just like pressing the button. Never connect it to mains power.

## Set up and run

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **File → Preferences → Additional Boards Manager URLs** add
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`.
   Then install **esp8266** in **Tools → Board → Boards Manager**.
3. If your computer doesn't see the board when you plug it in, install the
   [CP210x USB-to-UART driver](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).
4. Copy `firmware/GarageDoorOpener/secrets.example.h` to `secrets.h` in the same folder and enter your Wi-Fi name and password (the ESP8266 only uses 2.4 GHz Wi-Fi), and pick an OTA password. `secrets.h` is ignored by git.
5. Open `firmware/GarageDoorOpener/GarageDoorOpener.ino`, select the board **NodeMCU 1.0 (ESP-12E Module)** and its port, and click **Upload**.
6. Open the Serial Monitor at **115200 baud**. Once the board joins Wi-Fi it prints its IP address.

The board is also reachable as `http://garage-door.local:8043`. It's a good idea to give it a fixed IP address (a DHCP reservation) in your router, so your phone shortcut never needs changing.

Test it from a computer on the same network:

```bash
curl http://<board-ip>:8043/light/status   # {"lightOn":false}, nothing moves
curl http://<board-ip>:8043/light/on       # presses the button: the door moves
```

### Update over Wi-Fi (OTA)

After the first upload over USB, later updates can go over Wi-Fi, so the board can stay mounted by the opener:

1. Keep your computer on the same network as the board.
2. In the Arduino IDE open **Tools → Port** and pick the network port **garage-door at &lt;board-ip&gt;** (it can take a minute to appear).
3. Click **Upload** and enter the `OTA_PASSWORD` from `secrets.h` when asked.

The board restarts with the new firmware when the upload finishes. If the network port doesn't show up, upload over USB once more.

## Use it from your phone

**Actions - HTTP Request sender (iPhone):** create a new request with method **GET** and the URL `http://<board-ip>:8043/light/on`, name it "Garage", and tap it to press the button.

**Apple Shortcuts:** add a **Get Contents of URL** action with the same URL. Add the shortcut to your Home Screen, or run it with Siri.

**Postman or any other HTTP app:** send a `GET` request to the same URL.

Your phone has to be on your home Wi-Fi (or on a VPN into your home network) to reach the board.

## HTTP API

The board listens on port **8043**. Every endpoint answers a plain `GET` request with JSON.

| Request | What it does | Response |
|---------|--------------|----------|
| `GET /light/on` | Presses the button: closes the relay contact for 2 seconds, then releases it | `{"lightOn":true}` |
| `GET /light/off` | Releases the button (opens the relay contact) | `{"lightOn":false}` |
| `GET /light/status` | Reports whether the relay contact is closed right now | `{"lightOn":true}` or `{"lightOn":false}` |
| `GET /light/reset` | Restarts the board | `{"restarting":true}` |

`lightOn` means "relay contact closed". The endpoint and field names are kept from the original version so existing phone shortcuts keep working. The status reports the relay, not the door: the controller has no sensor, so it can't tell whether the door is open or closed.

The board restarts itself if it can't join Wi-Fi within about 30 seconds, and reconnects on its own if the Wi-Fi drops.

## Security

This version keeps security deliberately simple. It assumes it runs on **your own private home network**:

- There is no password, API key or login. Anyone who can reach the board on your network can press the button.
- Requests use plain HTTP, not HTTPS.
- Do **not** forward port 8043 on your router or otherwise expose the board to the internet. For remote use, connect your phone to your home network over a VPN.
- Firmware updates over Wi-Fi need the `OTA_PASSWORD` from `secrets.h`. Pick your own; don't keep the example value.

## Ideas for add-ons

- An API key or token required on every request
- HTTPS, or a reverse proxy in front of the board that adds authentication
- A magnetic reed switch on the door, so `/status` reports whether the door is really open or closed
- A Wi-Fi setup portal, so the Wi-Fi name and password don't have to be compiled in
- Apple HomeKit support (started on the `homekit` branch, not finished)

## License

[MIT](LICENSE)
