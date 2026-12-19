# piook

piook is a Linux command-line program for the Raspberry Pi. It reads outdoor temperature and relative humidity from the ClimeMET CM9088 weather station’s CM7-TX sensor and saves the latest reading in a one-line file.

You’ll need a 433 MHz on-off keying (OOK) receiver with a data output suitable for the Pi’s GPIO. The [original setup](memory/original-investigation.md#receiver-comparison) used an RXB6.

> **Before connecting the receiver**, check the data output and any pull-up voltage. Applying 5 V to a [3.3 V GPIO input](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#gpio) can permanently damage the Pi. Keep the data line disconnected until you’ve verified compatibility. The [wiring notes](memory/receiver.md#gpio-voltage) explain what remains unknown about the original circuit.

## Building piook

On Raspberry Pi OS Trixie or Debian 13, these packages provide GCC, Make, pkg-config and the development files for **libgpiod 2.x**.

```bash
sudo apt update
sudo apt install build-essential pkg-config libgpiod-dev
```

Run these commands from the project directory. Check that `pkg-config` reports a 2.x version before running `make`. You can build piook and check its options with the receiver disconnected.

```bash
pkg-config --modversion libgpiod
make
./piook --help
```

To install piook in `/usr/local/bin`, run `sudo make install`. To remove it, run `sudo make uninstall`.

## Running piook

Choose a file you can safely overwrite. This example listens on line 17 of `/dev/gpiochip0` and writes to `weather.txt`.

```bash
./piook --chip gpiochip0 --pin 17 --output weather.txt
```

Your account needs access to the GPIO chip and permission to write the file. `--pin` selects a [line offset on the chip](memory/receiver.md#selecting-a-line), which differs from the physical header position. The defaults are `/dev/gpiochip0` and line 7. Only `--output` (`-o`) is required.

Press **Ctrl+C** to stop. Add `--verbose` to see [GPIO event counts and sequence gaps](memory/receiver.md#interpreting-verbose-output) on exit.

## Reading the file

Each accepted message replaces the file contents with a single line. In this [synthetic example](memory/decoder.md#synthetic-checks), the first value is the temperature (23.4 °C) and the second is relative humidity (65%).

```text
23.40,65
```

A rejected message leaves the previous reading in place. The line has no timestamp, so check the file’s modification time if freshness matters. piook [accepts readings from any compatible sender](memory/decoder.md#fields-and-output) and can write humidity values above 100%.

See the [project notes](memory/summary.md#map) for the receiver tests, how the decoder works and the [open question about the start of each message](memory/decoder.md#finding-the-frame).
