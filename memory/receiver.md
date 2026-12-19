# From receiver to GPIO events

The [CM7-TX](../README.md#climemet-weather-station) sends short bursts about once a minute. The [receiver comparison](../README.md#433-mhz-radio-receivers) explains the choice of RXB6. The author reports poor reception beyond about 5 m with the XY-MK-5V and reception indoors from about 10 m away with the RXB6. Those distances describe one installation.

## GPIO voltage

**Risk of permanent damage.** The [wiring description](../README.md#connecting-to-a-raspberry-pi) names a +5 V receiver supply, describes a 10 kΩ pull-up to the positive rail and then connects the data line to a GPIO. A reader could take that rail to mean +5 V. [Raspberry Pi's GPIO input guidance](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio) (40-pin GPIO header, Inputs, consulted 19 December 2026) specifies 3.3 V logic and warns that applying 5 V to an input can permanently damage the processor.

The receiver supply and the data line's high voltage are separate questions. The checkout gives neither the actual pull-up rail voltage nor a schematic or measured signal levels for a specific module revision. The resistor value alone cannot establish a safe high level. Keep the line disconnected from the Pi until the receiver output and pull-up arrangement are verified to be compatible with that board. The original installation's electrical behaviour remains unknown.

## Selecting a line

The [README usage examples](../README.md#running-piook-usage) correspond to `parseOptions` and `main` in [piook.c](../src/piook.c). The normal run requires a nonempty `-o` output filename. The default chip is `/dev/gpiochip0`. For compatibility, `-c gpiochip1` opens `/dev/gpiochip1` and an absolute path passes through unchanged.

`-p` selects a line offset on that chip, default 7. The parser checks the numeric range 0–63. Availability still depends on the chip, permissions and any other consumer. Physical pin 7 on the [standard 40-pin header](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio) is GP4, so using the CLI default as a physical pin number can monitor the wrong line.

## Event capture

The [Makefile](../Makefile) gets libgpiod flags through `pkg-config`. The [documented dependency](../README.md#dependencies) is 2.x. The Makefile does not check the major version. Its default `-march=native` targets the build host's CPU, which matters if moving the binary to another Pi.

The [theory of operation](../README.md#theory-of-operation) describes an event handler timing its own calls. In [the current loop](../src/piook.c), `main` requests both edges on one input with a monotonic clock. Idle receiver noise can generate thousands of edges per second. The code requests a 256-event kernel queue and reads batches of up to 64 events so a delayed read can still deliver individually timestamped edges.

Each event supplies a rising (1) or falling (0) edge and a 64-bit timestamp. `main` divides nanoseconds by 1,000 before calling [`handleEvent`](../src/decoder.c). Pulse widths therefore come from [event time differences](decoder.md#pulse-timing), even when two events arrive in the same read. The one-second wait timeout lets the loop recheck the shutdown flag set on SIGINT or SIGTERM. Timeouts and shutdown leave a pending frame unprocessed.

## Interpreting verbose output

With `-v`, the exit report counts edges processed and missing line sequence numbers. A jump from 10 to 14 adds three to “sequence gaps”. That says nothing about how many messages were lost. A gap does not reset the decoder, and zero detected gaps cannot establish correct reception or a valid checksum.

The October 2026 port (`1474087`) introduced batching and diagnostics. The next commit (`2b64f00`) explicitly retained the queueing and gap report while removing temporary pulse, preamble, CRC and decode counters and bit dumps. The current [event loop](../src/piook.c) and [decoder](../src/decoder.c) show the boundary. If edges arrive but the file stays unchanged, the [framing and output checks](decoder.md#finding-the-frame) explain other possible causes.
