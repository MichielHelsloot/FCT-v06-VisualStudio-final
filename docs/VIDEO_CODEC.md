# Video codec

The flattened image contains 2886 frames of 2000 bytes starting at 0x191C30. The decoder expands packed nibbles through the original lookup table at 0x1107EC, interpolates rows and fills alternate scanlines. The three modes are half intensity, duplicate and mirrored.

The scene table at 0x1103CC determines start frame, direction, interval, count, display mode, overlay and palette effect. Palette effects evolve on refresh ticks independently of frame changes. Indexed pixels are converted to RGB after composition.
