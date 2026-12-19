At the start of each session, read and follow [Lode Working](lode-working.md).
Then read the [project summary](memory/summary.md) for context and any work in progress.
Project-specific rules in this file take precedence.

## Working on piook

- Start from the [README](README.md) and the relevant subject in the [map](memory/summary.md#map). Keep the distinction between observed radio signals, synthetic inputs and what the C code accepts. Record the source and units of timing or format claims.
- For C changes, follow the [build instructions](README.md#building-piook) on Linux with libgpiod 2.x. Check `pkg-config --modversion libgpiod`, run `make` and check `./piook --help`. The [Makefile](Makefile) currently runs no tests under `make test`. Report which checks ran and any limits on hardware verification.
- For decoder changes, compare against the [example frames](memory/decoder.md#synthetic-checks). For live checks, consult the [GPIO voltage finding](memory/receiver.md#gpio-voltage) first and use a disposable output path. A successful decode overwrites the file.
- Use the ignored root `tmp/` for scratch work. Keep the [shared instructions](lode-working.md) and [their licence and attribution](lode-working.LICENSE) together when updating Lode Working.
