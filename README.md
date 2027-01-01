# Contiki-NG / Cooja Smart Home

A request-driven IPv6 smart-home demonstrator. Browser requests go through Flask and
`aiocoap` to five independent Contiki-NG CoAP servers over the host's `tun0` interface.

## Architecture

`Browser ⇄ Flask ⇄ Python/aiocoap ⇄ tun0 ⇄ tunslip6 ⇄ RPL border router ⇄ CoAP motes`

The application does **not** periodically read temperature, lamp, door, fan, or PIR
status. Those values are fetched only after a user action. Security events are the
sole exception: the controller performs a lightweight GET of each mote's `/events`
resource at the configured event interval. This is event-queue polling, not sensor
telemetry. A successful event read acknowledges and clears that mote's queued events.

## Important simulation notes

* The address values in `controller/devices.json` are examples, not guaranteed Cooja
  assignments. Update them after inspecting each mote's IPv6 address in Cooja.
* The C sources target the Contiki-NG native CoAP engine (`coap-engine.h`) and the
  documented `RESOURCE`/`coap_activate_resource` server pattern.
  Build them in a checkout of Contiki-NG using the commands below.
* The Cooja project file is a reproducible configuration template. Cooja plugin and
  mote-type metadata can vary between Contiki-NG versions; import/build the mote
  applications in your installed Cooja version if it does not load them automatically.
* The PIR mote exposes `PUT /pir/trigger` for deterministic simulation testing; a
  false-to-true transition queues a motion event. The hardware hook `pir_gpio_rising_edge()`
  in `motes/pir/pir.c` can be connected to a real sensor interrupt. Button HAL/sensor
  events are queued separately when the selected platform supports them.
* The Contiki-NG platform's available LED definitions determine physical colors.
  `LEDS_RED`, `LEDS_GREEN`, and `LEDS_BLUE` are used when defined; the fallback
  third LED is `LEDS_YELLOW`. Verify the mapping for your selected platform.

## Prerequisites

* Linux (or WSL2 with working IPv6/TUN support), Python 3.10+
* Contiki-NG checkout with Cooja and Java dependencies installed
* `aiocoap` and Flask (the dashboard uses Server-Sent Events; no Flask-SocketIO dependency)

## Setup & Install

[reference] (https://docs.contiki-ng.org/en/develop/doc/getting-started/Toolchain-installation-on-Linux.html)

```bash
cd $HOME

git clone https://github.com/contiki-ng/contiki-ng.git

cd contiki-ng

git submodule update --init --recursive tools

cd examples

git clone https://github.com/abraham0x07/ContikiNG-SmartHome.git smart-home

cd smart-home

./scripts/setup.sh

```

Edit `controller/devices.json` with the real IPv6 addresses shown by Cooja. The
example addresses use the prefix from the requested setup.

## Run

1. Start Cooja and open `cooja/smart-home.csc`or `./scripts/run_cooja.sh`
2. Build all six mote firmwares with `CONTIKI_NG=$HOME/contiki-ng ./scripts/build_motes.sh`
   (or let Cooja compile them from the `.csc`). Start the border router as the RPL root.
3. In a Linux terminal, connect the slip radio:

   [reference] (https://docs.contiki-ng.org/en/develop/doc/tutorials/RPL-border-router.html)

   ```bash
   sudo $CONTIKI_NG/serial-io/tunslip6 -a 127.0.0.1 -p 60001 fd00::1/64
   ```
   or

    ```bash
   ./scripts/start_border_router.sh
   ```

4. Verify the tunnel and route:

   ```bash
   ip -6 addr show dev tun0
   ip -6 route
   ping -6 -I tun0 fd00::1
   ```
5. Start the controller:

   ```bash
   cd controller
   python3 -m venv .venv
   . .venv/bin/activate
   pip install -r requirements.txt
   python3 app.py
   ```

   or

   ```bash
   ./scripts/start_flask.sh
   ```

6. Open `http://127.0.0.1:5000` locally, or `http://LINUX_IPV4_ADDRESS:5000`
   from another device on the same LAN.

## API

* `GET /api/temperature` — user-triggered temperature request
* `GET /api/<device>` — user-triggered status request (`lamp`, `door`, `fan`, `pir`)
* `PUT /api/lamp` — JSON `{"state":"ON"|"OFF"}`
* `PUT /api/door` — JSON `{"state":"OPEN"|"CLOSED"}`
* `PUT /api/fan` — JSON `{"rpm":0..100}`
* `PUT /api/pir/trigger` — simulation input `{"motion":true|false}` (rising edge queues an event)
* `GET /api/events` — current security event history
* `GET /api/stream` — Server-Sent Events for dashboard updates

## Event semantics

Motes queue PIR rising-edge and physical button events. The controller checks only
`/events` at `event_poll_seconds`, default 1.0 s. This interval is configurable.
Each `/events` response dequeues one event. Avoid running multiple controllers against
the same simulation. If a mote is unreachable, its events remain
queued until connectivity returns (subject to mote reboot).

## Troubleshooting

* **No route / ENETUNREACH:** ensure `tun0` exists, the `fd00::/64` route points to
  it, and the border router is advertising the matching prefix.
* **CoAP timeout:** confirm the mote is running the correct app, its address/port
  matches `devices.json`, and UDP/5683 is reachable over `tun0`.
* **Address differs:** use Cooja's mote output / IPv6 neighbor view and update JSON.
* **No PIR input:** use the documented `PUT /api/pir/trigger` request for simulation,
  or connect `pir_gpio_rising_edge()` in `motes/pir/pir.c` to the target board GPIO input.
* **LED mismatch:** inspect `platform/<platform>/dev/leds.h` and adjust the documented
  macros. The fan is represented by LED levels, not a physical motor.
* **WSL networking:** Linux TUN and multicast/routing behavior depends on the WSL
  version and Windows networking mode. If `tun0` cannot be created, run the simulator
  and controller in a native Linux environment or configure supported mirrored networking.

## Validation status

The Python modules and JSON configuration are syntax-checked when generated. This
workspace does not contain a Contiki-NG checkout, Cooja runtime, Java toolchain, or
TUN device, so embedded compilation, simulation, and end-to-end IPv6 tests cannot be
claimed here. Use the build commands in `motes/README.md` on the target installation.

## Simulating a PIR edge

For a deterministic software test, send this request after Flask and the motes are
running:

```bash
curl -X PUT http://127.0.0.1:5000/api/pir/trigger \
  -H 'Content-Type: application/json' -d '{"motion":true}'
```

Reset the latched state with `curl -X PUT http://127.0.0.1:5000/api/pir/trigger -H 'Content-Type: application/json' -d '{"motion":false}'`. The false-to-true transition
creates one queued motion event. On physical hardware, connect the
`pir_gpio_rising_edge()` hook to the board's GPIO interrupt deferred into Contiki
process context. A button press is queued as a separate physical-button event on
platforms exposing the Contiki button API.
