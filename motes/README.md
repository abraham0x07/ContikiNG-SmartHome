# Mote applications and build

Each directory is an independent Contiki-NG application. Build from the Contiki-NG
root, for example:

```bash
cd "$CONTIKI_NG"
cd examples/smart-home/motes/temperature && make TARGET=cooja
```

Copy this project under `examples/smart-home` (or adjust `CONTIKI_PROJECT` paths).
The exact Cooja target name and platform LED macros depend on the checked-out release.

## CoAP API contract

All servers expose `/events` (GET), which returns at most one queued event per response
to stay within constrained CoAP payload sizes. The other resource contracts are documented in the root README.

## LED mapping

The code uses `LEDS_RED`, `LEDS_GREEN`, and `LEDS_BLUE` when defined; it falls back
to `LEDS_YELLOW` for the third indicator. On platforms whose `leds.h` assigns colors
differently, update `motes/common/device_leds.h`. In Cooja sky motes, the visual
LED colors/availability can differ from native motes.

## PIR / button

The PIR demo exposes a simulation input at `PUT /pir/trigger` with JSON `{"motion":true}`; a false-to-true transition queues an event. For real hardware, call `pir_gpio_rising_edge()` from deferred GPIO rising-edge handling. Physical button presses use the Contiki button HAL or `button_sensor` when supported by the platform.
