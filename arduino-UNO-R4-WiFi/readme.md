This project contains experiments for the Arduino UNO R4 WiFi. Open the
`firmware` directory as a PlatformIO project in VS Code.

## Firmware structure

- `firmware/src/main.cpp` is the only Arduino entry point.
- `firmware/src/network/` contains Wi-Fi, HTTP transport, API routing, and
  feature-specific HTTP handlers.
- `firmware/src/controllers/` contains hardware-facing controllers only.
- `firmware/src/services/` contains application behavior and business logic.
- `firmware/include/` contains the module interfaces.

HTTP routes delegate to feature handlers, which call application services;
services use controllers to operate hardware. Add new functionality as its
own service and handler instead of adding business logic to the HTTP server.
Sensor, relay, MQTT, and OTA modules can follow the same boundaries when
implemented.

## Wi-Fi setup

Wi-Fi credentials are provisioned by the React app and saved in the board's
EEPROM; no credentials are compiled into firmware. On first boot (or after
resetting the saved credentials), the board starts an open setup network named
`IIOT-X-WiFi` at `192.168.4.1`.

The app pre-fills `192.168.4.1` as the setup-network address. This is needed to
communicate with the board while the computer is connected directly to its
setup access point; users do not need to look up or manually enter that
address. It is not the Arduino's address after the board joins the home Wi-Fi.

1. Connect the computer to `IIOT-X-WiFi`.
2. Start the app from `arduino-UNO-R4-WiFi/client-app` with `npm install` and
   `npm run dev`, then open the Vite URL on that same computer.
3. Leave the pre-filled setup address unchanged. Select **Scan networks**,
   choose the home Wi-Fi, enter its password, and select **Save and connect**.
   The setup network is open, and credentials are sent over unencrypted local
   HTTP; provision only in a trusted environment.
4. Connect the computer to the same home Wi-Fi and select **Find Arduino**.
   The firmware advertises the stable hostname `iot-x.local` over mDNS, so the
   app can find the board without a user checking its DHCP address.
5. If the network does not support mDNS (for example, multicast is blocked or
   client isolation is enabled), enter the Arduino's private IP manually. Find
   it in the router's connected-device/DHCP list; a DHCP reservation can keep
   this fallback address stable.

The app's **Find Arduino** action requests `/wifi/status` from `iot-x.local`
and shows the connected SSID and current IP. It does not perform a broad
network scan. The hostname is only advertised in station mode, after joining
the home network. **Reset Wi-Fi credentials** erases the EEPROM record and
restarts setup mode; connect the computer to `IIOT-X-WiFi` to provision again.
Full UI flow, proxy limitations, and API routes are documented in
[`client-app/README.md`](./client-app/README.md).

Open the PlatformIO Serial Monitor at 115200 baud and press RESET to see
optional startup diagnostics. The firmware waits up to five seconds for the
USB serial connection before continuing. It prints the active mode, IP
address, and mDNS hostname, but never logs the saved password. mDNS is
implemented with the Arduino `ArduinoMDNS` library and its `Ethernet`
dependency declared in `firmware/platformio.ini`; mDNS handling runs in the
main loop while connected and is stopped on disconnect or when returning to
setup mode.

## LED behavior

The LED is initially off. To start blinking at boot, uncomment
`ledService.startBlinking(200);` in `firmware/src/main.cpp`. The HTTP endpoints
also control it:

- `GET /blink/fast` — blink every 200 ms
- `GET /blink/slow` — blink every 1000 ms
- `GET /blink/stop` — stop blinking
- `GET /status` — return the current LED state
