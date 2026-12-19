# From receiver to GPIO events

The CM7-TX sends a short radio burst about once a minute according to the [original receiver comparison](original-investigation.md#receiver-comparison). The RXB6 in that installation converted the signal to transitions on a data line. The Pi can see many transitions between bursts from receiver noise alone.

## GPIO voltage

**Risk of permanent damage.** [Raspberry Pi's GPIO input guidance](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio) (40-pin GPIO header, Inputs, consulted 19 December 2026) specifies 3.3 V logic and warns that applying 5 V to an input can permanently damage the processor. The [historical wiring description](original-investigation.md#historical-wiring) could be read as pulling the data line up to the receiver's +5 V supply.

The receiver supply and the data line's high voltage are separate questions. The checkout gives neither the actual pull-up rail voltage nor a schematic or measured signal levels for a specific module revision. The resistor value alone cannot establish a safe high level. Keep the line disconnected from the Pi until the receiver output and pull-up arrangement are verified to be compatible with that board. The original installation's electrical behaviour remains unknown.

## Selecting a line

The [README example](../README.md#running-piook) uses the long options in `parseOptions` in [piook.c](../src/piook.c). A normal run requires a nonempty output filename (`-o`, `--output`). The default chip is `/dev/gpiochip0`. With `-c` or `--chip`, `main` expands `gpiochip1` to `/dev/gpiochip1` and accepts an absolute path unchanged.

`-p` or `--pin` selects a line offset on that chip, default 7. The parser checks the numeric range 0–63. Availability still depends on the chip, permissions and any other consumer. Physical pin 7 on the [standard 40-pin header](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio) is GP4, so using the CLI default as a physical pin number can monitor the wrong line.

## Event capture

The [build](../README.md#building-piook) requires [libgpiod](https://git.kernel.org/pub/scm/libs/libgpiod/libgpiod.git/) 2.x. The [Makefile](../Makefile) gets compiler and linker flags through `pkg-config` without checking the major version. Its default `-march=native` targets the build host's CPU, which matters if moving the binary to another Pi.

The original description of timing successive handler calls fits the 2017 wiringPi implementation (`git show 27dea1e:src/piook.c`), where `handleInterrupt` called `micros()`. In [the current loop](../src/piook.c), `main` requests both edges on one input with a monotonic clock. Idle receiver noise can generate thousands of edges per second. The code requests a 256-event kernel queue and reads batches of up to 64 events so a delayed read can still deliver individually timestamped edges.

Each event supplies a rising (1) or falling (0) edge and a 64-bit timestamp. `main` divides nanoseconds by 1,000 before calling [`handleEvent`](../src/decoder.c). Pulse widths therefore come from [event time differences](decoder.md#pulse-timing), even when two events arrive in the same read. The one-second wait timeout lets the loop recheck the shutdown flag set on SIGINT or SIGTERM. Timeouts and shutdown leave a pending frame unprocessed.

## Interpreting verbose output

With `-v`, the exit report counts edges processed and missing line sequence numbers. A jump from 10 to 14 adds three to “sequence gaps”. That says nothing about how many messages were lost. A gap does not reset the decoder, and zero detected gaps cannot establish correct reception or a valid checksum.

The October 2026 port (`1474087`) introduced batching and diagnostics. The next commit (`2b64f00`) explicitly retained the queueing and gap report while removing temporary pulse, preamble, CRC and decode counters and bit dumps. The current [event loop](../src/piook.c) and [decoder](../src/decoder.c) show the boundary. If edges arrive but the file stays unchanged, the [framing and output checks](decoder.md#finding-the-frame) explain other possible causes.
