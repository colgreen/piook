# piook at a glance

piook is a Linux command-line receiver for the ClimeMET CM9088 weather station's CM7-TX outdoor sensor. A 433 MHz receiver turns the radio signal into GPIO transitions on a Raspberry Pi. piook times those transitions, checks each candidate message and overwrites a file with the latest accepted temperature in °C and relative humidity in percent.

**Before connecting hardware**, check the [GPIO voltage risk](receiver.md#gpio-voltage). The README's pull-up description could put 5 V on a 3.3 V input.

## Current state

The [header](../src/piook.h) identifies version 1.1.0. The [libgpiod 2 port](receiver.md#event-capture) is in place. At `2b64f00`, the checkout has no automated tests or recorded transmissions. [Synthetic checks](decoder.md#synthetic-checks) confirm that the decoder looks for `0xF4` where the [README](../README.md#message-format) says `0xF8`. The transmitted pattern remains unconfirmed.

No follow-up work has been agreed. Both drafts below are **Proposed**.

- **Proposed** — [Verify the receiver wiring](plans/receiver-wiring.md). This takes priority before live checks because an excessive voltage can damage the Pi.
- **Proposed** — [Verify the message format](plans/message-format.md). The preamble determines whether a reading reaches the file. Existing recordings could settle this independently of new hardware work.

## Map

| Subject | Where to look |
| --- | --- |
| Equipment and reception | [Receiver notes](receiver.md) connect the [original observations](../README.md#433-mhz-radio-receivers) to the wiring question, line selection, event buffers and loss counters. |
| Building and running | [Dependencies](../README.md#dependencies), [Makefile](../Makefile) and [usage](../README.md#running-piook-usage) cover the Linux build and options. [Local instructions](../AGENTS.md#working-on-piook) list checks. |
| Decoding a reading | [Pulse timing and framing](decoder.md) trace an edge through the preamble search, five-byte extraction and checksum. [Example frames](decoder.md#synthetic-checks) show which inputs reach the file. |
| Reading the result | [Fields and output](decoder.md#fields-and-output) cover sign, precision, humidity, sensor identity and why an unchanged file may be stale. |

## Terminology

- **OOK** means on-off keying. The sensor varies the time the carrier is off to convey a bit. A GPIO **edge** is a transition at the receiver output. A **pulse** here is the interval ending at an edge.
- A **line offset** selects a GPIO line within a chip. Physical header positions use a different numbering scheme.
- A **nibble** is four bits. The **preamble** is the pattern used to locate a message. The README numbers all six bytes of a frame, while the decoder indexes only the final five.
- **CRC-8** is the one-byte consistency check. **RH** means relative humidity. A passing checksum alone says nothing about the sender's identity or whether the RH value is plausible.
