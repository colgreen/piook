# From pulses to a reading

## Pulse timing

The [GPIO loop](receiver.md#event-capture) passes each edge to `handleEvent` in [decoder.c](../src/decoder.c). The nominal durations in the [original pulse analysis](original-investigation.md#pulse-recordings) match the constants in that file. The table shows the inclusive windows in `decodePulse`, including the 250 µs tolerance. The edge ends the interval being classified.

| Edge passed in | Elapsed time | Decoder label | Meaning |
| --- | --- | --- | --- |
| Rising (1) | 750–1,250 µs | `PULSE_ON` | Arms the next data bit |
| Falling (0) | 250–750 µs | `PULSE_SHORT_OFF` | 1 |
| Falling (0) | 1,250–1,750 µs | `PULSE_LONG_OFF` | 0 |

These labels describe the decoder's interpretation. The receiver's electrical polarity would need a capture to confirm. The handler updates its previous timestamp even when it ignores an interval shorter than 250 µs. It only stores an off pulse after an on pulse. A second on pulse leaves it waiting for an off pulse.

The [buffer limit](../src/piook.h) is 128 bits. Trying to append another resets the sequence. Otherwise an unrecognised interval of at least 250 µs triggers a search and then a reset. Simply receiving the last checksum bit never triggers a write. Silence alone produces no edge, and extra accepted bits before the noise boundary can invalidate the length.

## Finding the frame

**The preamble differs between the original account and the code.** The [reported frame layout](original-investigation.md#reported-frame-layout) describes 48 bits beginning `0xFF8`. The author wrote that piook searched for `0xF8` because noise could mask the first nibble. In [piook.h](../src/piook.h), `PREAMBLE_SEQ` is four short pulses, long, short, long, long. With short = 1 and long = 0, this spells `11110100` or **`0xF4`**.

The difference predates the libgpiod port. In the 2017 revision, `git show 27dea1e:README.md` gives `0xF8`. In `git show 27dea1e:src/piook.c`, the array `{1,1,1,1,2,1,2,2}` uses 1 for short and 2 for long, giving the same `0xF4` as today's header.

In [decoder.c](../src/decoder.c), three details explain why changing a single constant could stop updates.

1. Despite a comment about recent data, `scanForPreamble` walks forward from index zero. Only the first match is tried. If it fails later checks, a second match in that buffer gets no attempt.
2. `handleEvent` passes **match index + 4** to `processSequence`. The parameter already points at the first bit to pack, despite its name and comment. Four of the eight matched bits become the high nibble of `data[0]`. A match at bit 4 of a 48-bit frame leaves exactly 40 bits starting at bit 8. A match at bit 0 of a 44-bit capture works too.
3. Exactly five bytes must remain, packed most significant bit first. `crc8` starts at zero and uses polynomial `0x31`, MSB first, over `data[0..3]`. The result must equal `data[4]`. The overlapping nibble participates in this check, so a comparison between prefixes needs a fresh checksum for each.

The [original investigation](original-investigation.md#pulse-recordings) compared pulse recordings against indoor readings. No such recording accompanies this checkout. A capture with known readings and edge polarity could establish the actual prefix and alignment. The [synthetic cases](#synthetic-checks) establish only the software behaviour.

## Fields and output

| [Original frame](original-investigation.md#reported-frame-layout) nibble numbers | [`processSequence`](../src/decoder.c) interpretation |
| --- | --- |
| 0–2 | The first nibble can be absent. The next two form the search pattern. Nibble 2 also begins the checked bytes. |
| 3–4 | The ID spans the low half of `data[0]` and high half of `data[1]`. It affects the checksum. piook performs no pairing, so another compatible sender can overwrite the reading. |
| 5–7 | Bit 3 of `data[1]` selects negative sign. Bits 2–0 and all of `data[2]` give the magnitude in tenths of a degree Celsius. |
| 8–9 | `data[3]` is an unsigned humidity byte. The original account says values above 100 are unused. The decoder accepts them when the CRC matches. Actual transmitter behaviour is unknown. |
| 10–11 | `data[4]` is the transmitted CRC. |

The original magnitude calculation says 2027. Eleven bits give 2047, consistent with the code and the stated ±204.7 °C encoding limits. The file shows two decimal places, but the encoded step is 0.1 °C. The `23.45,65` example in [`printHelp`](../src/piook.c) illustrates the layout with a temperature the decoder cannot produce. The [README example](../README.md#reading-the-file) uses a value from the synthetic checks below.

After acceptance, `processSequence` opens the output with `"w"` and writes one `temp,RH` line with a newline. A rejected frame leaves the previous file in place. There is no timestamp in the line. Opening the file truncates it before writing, so a concurrent reader can see an empty file. Open failures are reported, but write and close results go unchecked. The console's success message alone cannot confirm a saved reading.

## Synthetic checks

On 19 December 2026 a temporary GCC harness linked [decoder.c](../src/decoder.c) from `2b64f00` directly on Windows. It checked the output after each case in order. The [Makefile](../Makefile) test target only prints a placeholder. These checks bypassed Linux GPIO, the radio and the CLI.

To reproduce, define `char *g_outputFilename` pointing to a disposable file containing a marker. Start with `handleEvent(0, 10000)`. For each bit, most significant first, advance the timestamp by 1,000 µs and send a rising edge, then by 500 µs for 1 or 1,500 µs for 0 and send a falling edge. End each case with a rising edge after 3,000 µs and a falling edge another 3,000 µs later. The first of those two triggers the search.

| Hex input | Observed file contents after the boundary |
| --- | --- |
| `FF 82 A0 EA 41 CE` | Marker unchanged. The checksum matches but the pattern is absent. |
| `FF 42 A0 EA 41 DF` | `23.40,65`. The marker was still present just before the boundary. |
| `F 42 A8 7B 63 D0` (44 bits) | `-12.30,99` |
| `FF 42 A0 EA 41 DE` (bad checksum) | Still `-12.30,99` |
| `FF 42 A0 EA 65 9D` with the last bit omitted | Still `-12.30,99` |
| `FF 42 A0 EA 65 9D` | `23.40,101` |
| `FF 42 A7 FF 64 56` | `204.70,100` |
| `FF 42 AF FF 01 4A` | `-204.70,1` |
