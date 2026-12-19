# Verify the receiver wiring

**Proposed** — No hardware work or wiring recommendation has been agreed.

**Keep the data line disconnected until the receiver output and pull-up voltage are verified for the Pi.** The [original account](../original-investigation.md#historical-wiring) leaves room to interpret the positive rail as +5 V. Applying 5 V to a [GPIO input](../receiver.md#gpio-voltage) can permanently damage the Pi. Successful decoding cannot establish electrical compatibility.

1. Identify the exact receiver revision and Pi model. Look first for the original wiring diagram, module specifications and any measurements. Distinguish the supply pin, pull-up rail and data output.
2. Compare the possible data-line levels with the board's GPIO specifications. Keep the Pi disconnected from the signal while compatibility is uncertain. Record which module variants the evidence covers and where it falls short.
3. Discuss the evidence and wording with the user before adding any wiring recommendation to the [README](../../README.md). If the original circuit cannot be established, keep that uncertainty separate from any verified recommendation.

The result should let a reader identify the supported equipment, check the electrical limits and see which connections remain unverified. Keep the evidence in the [receiver notes](../receiver.md).
