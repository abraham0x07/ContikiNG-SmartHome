# Cooja simulation

`smart-home.csc` defines six Contiki mote types and six mote instances (one RPL
border router plus the five device roles), with the Serial Socket server configured
on UDP port 60001. It expects this project to be located at
`$CONTIKI_NG/examples/smart-home`.

Open the file using the Cooja version bundled with your Contiki-NG checkout. Cooja
will compile each mote type using its Makefile command. If your installed Cooja has
renamed an interface/plugin class, re-save a simulation from that version and retain
the source paths and mote IDs from this file. The runtime was not available in the
file-generation environment, so successful load/compile is not asserted.

After opening: start the simulation, ensure the Serial Socket Server on mote ID 1
is listening on 60001, then run `scripts/start_border_router.sh` from Linux. Inspect
the IPv6 addresses in Cooja and update `controller/devices.json`; the example address
values are not guaranteed to match the actual generated addresses.
