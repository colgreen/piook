# Verify the message format

**Proposed** — No protocol change, test suite or capture work has been agreed.

Start with the [preamble and alignment discrepancy](../decoder.md#finding-the-frame). A mismatch can discard a whole transmission before any reading is written. The [synthetic checks](../decoder.md#synthetic-checks) distinguish the two prefixes in software. They cannot establish which prefix a CM7-TX sends.

1. Look for original recordings paired with indoor readings and the receiver model. Existing captures can be studied offline. Any new live capture depends on [verified GPIO compatibility](../receiver.md#gpio-voltage).
2. Compare edge polarity and timing with the [pulse windows](../decoder.md#pulse-timing). Locate the preamble, count the remaining bits from the four-bit offset and check the CRC and decoded fields against known readings across several bursts.
3. Compare the results with the [reported frame layout](../original-investigation.md#reported-frame-layout). Discuss which behaviour the evidence supports before revising the [interpretation](../decoder.md#finding-the-frame) or [decoder](../../src/decoder.c). Treat whether to reject RH above 100 as a separate decision from what the transmitter normally sends.
4. If a change is agreed, preserve representative cases for repeatable tests, including a damaged checksum and a missing leading nibble. Check both file updates and rejection without overwriting the previous reading.

Record the evidence and any remaining uncertainty in the [decoder notes](../decoder.md). Without a reliable capture, keep the on-air pattern open.
