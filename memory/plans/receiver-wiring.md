# Verify the receiver wiring

**Proposed** — No hardware work or changes to the wiring instructions have been agreed.

**Keep the data line disconnected until the receiver output and pull-up voltage are verified for the Pi.** The [README](../../README.md#connecting-to-a-raspberry-pi) leaves room to interpret the positive rail as +5 V. Applying 5 V to a [GPIO input](../receiver.md#gpio-voltage) can permanently damage the Pi. Successful decoding cannot establish electrical compatibility.

1. Identify the exact receiver revision and Pi model. Look first for the original wiring diagram, module specifications and any measurements. Distinguish the supply pin, pull-up rail and data output.
2. Compare the possible data-line levels with the board's GPIO specifications. Keep the Pi disconnected from the signal while compatibility is uncertain. Record which module variants the evidence covers and where it falls short.
3. Discuss the evidence and the wording with the user before changing the README. If the original circuit cannot be established, distinguish an unverified historical description from any verified recommendation.

The result should let a reader identify the supported equipment, check the electrical limits and see which connections remain unverified. Keep the evidence in the [receiver notes](../receiver.md).
