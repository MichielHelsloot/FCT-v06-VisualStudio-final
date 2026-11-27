# Reconstruction notes

Offsets refer to the flattened PMODE/W image, not offsets in the compressed DOS executable.

| Offset | Interpretation |
|---|---|
| 0x1103CC | 37 scene records, seven 32-bit fields each |
| 0x1107EC | Horizontal video expansion lookup |
| 0x191C30 | Packed video frames |
| 0x1816CC | Tracker period table |
| 0x166B44 | Star coordinate table |
| 0x166414 | Scroller glyph metadata |
| 0x16EC4C | Original scroller text |
| 0x16F268 | Scroller bitmap |

The decoder is associated with routine 0xE5A8. The starfield model draws on routines 0xE806, 0xE980, 0xEB34, 0xEC0C and 0xED53. These are reconstruction references, not a complete annotated disassembly.

Original assets are retained. The software mixer and Windows interface are modern implementations. Exact GF1 hardware behaviour has not been established.
