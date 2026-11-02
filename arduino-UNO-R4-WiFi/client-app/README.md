# IOT-X device app

## Run the app

The app and its Vite development proxy must run on the computer that will
connect to the Arduino. Start the app from this directory:

```sh
npm install
npm run dev
```

## Wi-Fi setup and device discovery

The board stores Wi-Fi credentials in EEPROM; credentials are not compiled into
the firmware. On first boot, or after **Reset Wi-Fi credentials**, the board
starts its setup access point, `IIOT-X-WiFi`, at `192.168.4.1`. The app
pre-fills that setup address so the user does not need to discover or type it.
This address is only for the board's setup access point; it is not the board's
address on the home network.

1. Connect the computer to the board's `IIOT-X-WiFi` access point.
2. Open the app. The **Arduino address** field is pre-filled with
   `192.168.4.1`; leave it as-is during initial setup.
3. Select **Scan networks**, choose the home Wi-Fi, enter its password, and
   select **Save and connect**.
4. Connect the computer to that same home Wi-Fi. Select **Find Arduino**. The
   board advertises `iot-x.local` using mDNS, and the app uses that hostname
   instead of requiring the user to find the board's DHCP-assigned IP.
5. If mDNS is unavailable on the network, enter the board's current private IP
   address in **Arduino address**. It can be found in the router's connected
   device/DHCP list. A DHCP reservation can keep that fallback address stable.

The **Find Arduino** action uses `GET /wifi/status` at `iot-x.local` and reports
the board's SSID and IP when it is connected. It does not scan the home network
for devices. The hostname is advertised only in station mode after the board
has joined Wi-Fi; use the pre-filled setup address while connected directly to
the setup access point. After a successful credential reset, the app returns
the address field to the setup IP and uses that address for Wi-Fi scans while
the board is in provisioning mode.

The setup access point is open, and Wi-Fi credentials are sent over
unencrypted local HTTP. Provision only in a trusted environment. The
development proxy is restricted to requests from localhost and forwards only
to private IPv4 addresses or the configured `iot-x.local` hostname. This
browser-facing proxy avoids CORS issues; it is part of the Vite development
server, not a production service.

If **Find Arduino** cannot connect, confirm that the computer and board are on
the same Wi-Fi, that the router allows client-to-client and multicast/mDNS
traffic, and that the board has finished connecting. Some guest networks,
access points with client isolation, and networks that block multicast do not
support mDNS. In those cases, enter the board's IP manually.

**Reset Wi-Fi credentials** erases the stored credentials and restarts the
setup access point. Connect the computer to `IIOT-X-WiFi` again to provision
another network. The serial monitor at 115200 baud is optional for normal
operation; it can be used for diagnostics and displays the connection mode,
IP address, and mDNS hostname without logging the saved password.

## Device API

- `GET /wifi/status` — setup/station mode, SSID, connection state, and current IP
- `GET /wifi/networks` — scan results in setup mode only
- `POST /wifi/credentials` — JSON body: `{"ssid":"...","password":"..."}`;
  validates and stores credentials, then switches to station mode
- `DELETE /wifi/credentials` — erase saved Wi-Fi details and restart setup
- `GET /blink/fast`, `GET /blink/slow`, `GET /blink/stop`, `GET /status` — LED
  controls and status

## Firmware discovery implementation

The firmware uses the Arduino `ArduinoMDNS` library and its `Ethernet`
dependency (declared in `firmware/platformio.ini`) to advertise the fixed
hostname `iot-x.local` on the home network. mDNS processing runs in the main
loop while the board is connected; the responder is stopped on disconnect or
when returning to setup mode. The station IP remains DHCP-assigned and can
change; mDNS is the preferred stable connection name.
