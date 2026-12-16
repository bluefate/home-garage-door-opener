# Home Garage Door

Open and close a garage door from your phone with an ESP8266 (NodeMCU) and a relay wired across the opener's wall-button terminals.

## Repository layout

```
firmware/GarageDoorOpener/   the controller firmware (one sketch that evolves through history)
experiments/                 small test sketches written along the way
docs/notes/                  setup notes
```

## Hardware (`main`)

- NodeMCU ESP8266 board
- Relay module (3.3 V-triggerable input)
- Two wires to the garage opener's wall-button terminals

| From | To |
|------|----|
| NodeMCU `D7` (GPIO13) | Relay `IN` |
| NodeMCU `VIN` (5 V from USB) | Relay `VCC` |
| NodeMCU `GND` | Relay `GND` |
| Relay `COM` and `NO` | The two wall-button terminals on the opener |

> **Safety:** the relay only bridges the low-voltage wall-button circuit, exactly like pressing the button. Never connect it to mains power. Keep the door in sight when you trigger it remotely.

## Building

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **File → Preferences → Additional Boards Manager URLs** add
   `http://arduino.esp8266.com/stable/package_esp8266com_index.json`,
   then install **esp8266** from the Boards Manager and select your NodeMCU board.
3. Copy `firmware/GarageDoorOpener/secrets.example.h` to `secrets.h` in the same folder and fill in your Wi-Fi details. `secrets.h` is ignored by git.
4. Open `firmware/GarageDoorOpener/GarageDoorOpener.ino` and upload it.

The serial monitor (115200 baud) prints the board's IP address once it joins Wi-Fi. The board announces itself as `Garage3` and on mDNS as `esp8266.local`.

## HTTP API (`main`)

The controller listens on port **8043**.

| Request | What it does | Response |
|---------|--------------|----------|
| `GET /light/on` | Presses the button: relay on for 2 seconds, then off | `{"lightOn":true}` |
| `GET /light/off` | Releases the relay | `{"lightOn":false}` |
| `GET /light/status` | Reports the relay state | `{"lightOn":true}` or `{"lightOn":false}` |
| `GET /light/reset` | Restarts the board | |

("light" is left over from the first prototype, which switched an LED.)

Any HTTP client on the same network works:

```bash
curl http://<board-ip>:8043/light/on
```

- **Postman** (or any REST client): send a `GET` to the URL above.
- **iPhone:** an HTTP request app, or a Shortcuts shortcut with the **Get Contents of URL** action pointed at `http://<board-ip>:8043/light/on`. You can then add it to the Home Screen or trigger it with Siri.

There is no authentication, so keep the controller on a trusted network and don't expose port 8043 to the internet.

## HomeKit version

Check out the `homekit` branch; its README covers the HomeKit setup. That work was never finished.

## License

[MIT](LICENSE)
