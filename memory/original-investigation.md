# How the CM7-TX signal was decoded

Colin’s account dates from 26 January 2017 and carries a revision date of 28 December 2025. This record draws on the last full version before the README became a user guide (`git show d2c4e57:README.md`). The observations come from one installation. The repository contains no raw recordings to check the interpretation against.

## Receiver comparison

The [ClimeMET CM9088](https://www.climemet.com/products/cm9088-temperature-and-humidity-forecast-station) has an indoor LCD display and a [CM7-TX outdoor sensor](https://www.climemet.com/products/cm7-tx-temperature-transmitter). The sensor was observed to send short bursts of temperature and relative humidity data about once a minute using 433 MHz on-off keying (OOK).

Colin tried two receivers, citing this [comparison of 433 MHz modules](http://www.guillier.org/blog/2014/10/new-rf-433mhz-receiver/).

| Receiver | Description in the account | Reception in that installation |
| --- | --- | --- |
| XY-MK-5V | Thought to be regenerative or superregenerative | No clean signal beyond about 5 m |
| RXB6 | Superheterodyne | Received indoors from the outdoor sensor about 10 m away |

## Historical wiring

**Keep the data line disconnected until you have checked [GPIO voltage compatibility](receiver.md#gpio-voltage).** Applying 5 V to a Pi GPIO input can permanently damage the processor.

The account describes both modules as having a +5 V supply, ground and a data output. It mentions a 10 kΩ pull-up to “the positive power rail” to prevent the data line floating, then describes connecting the line to a GPIO input. It does not identify the pull-up rail voltage or give a measured high level. The actual circuit remains unverified.

## Pulse recordings

Colin recorded the receiver output through a PC audio line-in using [Audacity](http://www.audacityteam.org/) on Windows. He compared the pulse trains with readings on the indoor display to locate the fields. He briefly put the remote unit in a freezer to investigate negative temperatures and used an oven on low heat to explore higher readings. These are historical experiments. The account gives no electrical limits for the audio input or safe operating temperatures for the sensor.

The following nominal durations come from the account’s analysis of several transmissions. They describe the carrier. The [decoder’s timing windows](decoder.md#pulse-timing) describe how the software classifies GPIO edges.

| Carrier interval | Reported duration | Interpretation |
| --- | ---: | --- |
| On | 1,000 µs | Precedes a bit |
| Short off | 500 µs | 1 |
| Long off | 1,500 µs | 0 |

## Reported frame layout

The account describes 48 bits in six bytes, numbered from zero. Each table cell gives the nibble number followed by the proposed field. **The preamble is disputed.** See [what the decoder searches for](decoder.md#finding-the-frame) before using this layout.

| Byte | High nibble | Low nibble |
| --- | --- | --- |
| 0 | 0 · Preamble `0xF` | 1 · Preamble `0xF` |
| 1 | 2 · Preamble `0x8` | 3 · Sensor ID, high |
| 2 | 4 · Sensor ID, low | 5 · Temperature, sign and high bits |
| 3 | 6 · Temperature, middle | 7 · Temperature, low |
| 4 | 8 · Humidity, high | 9 · Humidity, low |
| 5 | 10 · CRC-8, high | 11 · CRC-8, low |

Colin reported that noise often masked the first nibble of `0xFF8` and speculated that the sensor sent extra leading bits to allow for this. The account gives `0xF8` as piook’s search pattern. The [2017 and current code](decoder.md#finding-the-frame) both use `0xF4`. The transmitted pattern remains unknown.

According to the account, the outdoor unit chose an ID at power-up. The indoor display learnt the first ID it received and ignored others. Colin suggested the ID might be random but had not checked how it changed. piook does no such pairing.

The account gives a temperature sign bit and an 11-bit magnitude in tenths of a degree Celsius. It prints 2027 as the maximum magnitude alongside limits of ±204.7 °C. It also describes whole percentages of relative humidity from 0 to 100. The [field analysis](decoder.md#fields-and-output) compares those claims with the code and the [synthetic checks](decoder.md#synthetic-checks).

## Sources cited in the investigation

- Luc Small, [Weather station hacking, part 1](http://lucsmall.com/2012/04/27/weather-station-hacking-part-1/) and [part 2](http://lucsmall.com/2012/04/29/weather-station-hacking-part-2/). The comment on [`crc8`](../src/decoder.c) also credits Small and the Arduino OneWire library.
- Princetronics, [Reading 433 MHz codes with a Raspberry Pi and receiver](http://www.princetronics.com/how-to-read-433-mhz-codes-w-raspberry-pi-433-mhz-receiver/).
- SusaNet, [Reading WH1081 weather sensors with an RFM01 and RFM12B](http://www.susa.net/wordpress/2012/08/raspberry-pi-reading-wh1081-weather-sensors-using-an-rfm01-and-rfm12b/).
