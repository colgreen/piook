# piook at a glance

piook is a Linux command-line receiver for the ClimeMET CM9088 weather station's CM7-TX outdoor sensor. A 433 MHz receiver turns the radio signal into GPIO transitions on a Raspberry Pi. piook times those transitions, checks each candidate message and overwrites a file with the latest accepted temperature in °C and relative humidity in percent.

**Before connecting hardware**, check the [GPIO voltage risk](receiver.md#gpio-voltage). The original pull-up voltage is unknown. Applying 5 V to a 3.3 V GPIO input can permanently damage the Pi.

## Current state

The [header](../src/piook.h) identifies version 1.1.0. The [libgpiod 2 port](receiver.md#event-capture) is in place. The repository has no automated test suite or recorded transmissions. [Synthetic checks](decoder.md#synthetic-checks) confirm that the decoder looks for `0xF4` where the [original account](original-investigation.md#reported-frame-layout) says `0xF8`. The transmitted pattern remains unconfirmed.

The README review used the source and existing synthetic results. Verification on the Pi remains a possible follow-up. The [build and help checks](../README.md#building-piook) can run with the receiver disconnected.

- **Proposed** — [Verify the receiver wiring](plans/receiver-wiring.md). This takes priority before live checks because an excessive voltage can damage the Pi.
- **Proposed** — [Verify the message format](plans/message-format.md). The preamble determines whether a reading reaches the file. Existing recordings could settle this independently of new hardware work.

## Map

The [README](../README.md) is the user guide. Keep technical details, evidence and open questions here in the Lode so readers can distinguish the original observations from what the current software accepts.

| Subject | Where to look |
| --- | --- |
| Building and running | [Build instructions](../README.md#building-piook), [Makefile](../Makefile) and [usage](../README.md#running-piook) cover the Linux build and options. [Local instructions](../AGENTS.md#working-on-piook) list checks. |
| Original investigation | [Receiver trials and pulse recordings](original-investigation.md) explain how the [six-byte frame layout](original-investigation.md#reported-frame-layout) was inferred and include the original sources. |
| Equipment and reception | [Receiver notes](receiver.md) cover GPIO voltage, line selection, event timestamps, buffers and loss counters. |
| Decoding a reading | [Pulse timing and framing](decoder.md) trace an edge through the preamble search, five-byte extraction and checksum. [Example frames](decoder.md#synthetic-checks) show which inputs reach the file. |
| Reading the result | [Fields and output](decoder.md#fields-and-output) cover sign, precision, humidity, sensor identity and why an unchanged file may be stale. |

## Terminology

- **OOK** means on-off keying. The sensor varies the time the carrier is off to convey a bit. A GPIO **edge** is a transition at the receiver output. A **pulse** here is the interval ending at an edge.
- A **line offset** selects a GPIO line within a chip. Physical header positions use a different numbering scheme.
- A **nibble** is four bits. The **preamble** is the pattern used to locate a message. The original frame table numbers all six bytes, while the decoder indexes only the final five.
- **CRC-8** is the one-byte consistency check. **RH** means relative humidity. A passing checksum alone says nothing about the sender's identity or whether the RH value is plausible.
