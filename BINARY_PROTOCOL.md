# Binary protocol v1

Textual output is the frame's bytes rendered most-significant-bit first, eight characters per byte. No spaces or line wraps are inserted by GRUG. This bit string is a text representation of a framed message; it is not a machine-code executable.

| Offset | Size | Meaning |
|---|---:|---|
| 0 | 4 | ASCII identifier `GRUG` |
| 4 | 1 | Version (`1`) |
| 5 | 1 | Message type: question 1, C++ response 2, data 3, error 4 |
| 6 | 1 | Payload encoding (`1` = UTF-8 bytes) |
| 7 | 1 | Reserved flags (zero in v1) |
| 8 | 8 | Payload byte length, unsigned big-endian |
| 16 | N | Payload bytes |
| 16+N | 4 | CRC-32/ISO-HDLC over all prior frame bytes, big-endian |

`/decode <bits>` checks bit syntax, identifier, version, type, encoding, length, and checksum before printing payload. `decode(encode(bytes)) == bytes` is covered by the unit test for representative UTF-8 bytes. The protocol is currently in-process library code; no compatibility promise exists beyond version 1.
