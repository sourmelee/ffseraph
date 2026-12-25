"""The pixels of a PNG file and back, with the standard library only: the launcher program carries no imaging library."""
import struct
import zlib

SIGNATURE = b"\x89PNG\r\n\x1a\n"
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def chunks(data):
    if data[:8] != SIGNATURE:
        raise ValueError("Not a PNG picture")
    at = 8
    while at + 12 <= len(data):
        length, = struct.unpack_from(">I", data, at)
        yield data[at + 4:at + 8], data[at + 8:at + 8 + length]
        at += 12 + length


def unfiltered(raw, rows, stride, unit):
    """The bytes of all rows without their filters."""
    out, above, at = bytearray(), bytes(stride), 0
    for _ in range(rows):
        kind, line = raw[at], bytearray(raw[at + 1:at + 1 + stride])
        at += 1 + stride
        if len(line) != stride or kind > 4:
            raise ValueError("Damaged PNG picture")
        if kind == 1:
            for i in range(unit, stride):
                line[i] = line[i] + line[i - unit] & 255
        elif kind == 2:
            line = bytearray(value + up & 255 for value, up in zip(line, above))
        elif kind == 3:
            for i in range(stride):
                line[i] = line[i] + ((line[i - unit] if i >= unit else 0) + above[i] >> 1) & 255
        elif kind == 4:
            for i in range(stride):
                left, corner = (line[i - unit], above[i - unit]) if i >= unit else (0, 0)
                up = above[i]
                guess = left + up - corner
                a, b, c = abs(guess - left), abs(guess - up), abs(guess - corner)
                line[i] = line[i] + (left if a <= b and a <= c else up if b <= c else corner) & 255
        out += line
        above = line
    return bytes(out)


def png_pixels(data):
    """(width, height, RGBA bytes). For the pictures of the game: up to 8 bits a channel, not interlaced."""
    head, packed, palette, clear = None, bytearray(), b"", b""
    for kind, body in chunks(data):
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = body
        elif kind == b"tRNS":
            clear = body
        elif kind == b"IDAT":
            packed += body
    if head is None or head[2] not in (1, 2, 4, 8) or head[3] not in CHANNELS or head[6]:
        raise ValueError("Unsupported PNG picture")
    width, height, depth, colour = head[:4]
    if not 0 < width <= 4096 or not 0 < height <= 4096:
        raise ValueError("Unsupported PNG picture")
    bits = depth * CHANNELS[colour]
    stride = (width * bits + 7) // 8
    lines = unfiltered(zlib.decompress(bytes(packed)), height, stride, max(1, bits // 8))
    if colour == 6:
        return width, height, lines
    if depth < 8:
        wide = bytearray()
        for row in range(height):
            line = lines[row * stride:(row + 1) * stride]
            wide += bytes(line[i * depth // 8] >> 8 - depth - i * depth % 8 & (1 << depth) - 1 for i in range(width))
        lines = bytes(wide)
    count = width * height
    out = bytearray(b"\xff" * (4 * count))
    if colour == 3:
        table = bytearray(256 * 4)
        for i in range(256):
            table[i * 4:i * 4 + 4] = (palette[i * 3:i * 3 + 3] or bytes(3)) + (clear[i:i + 1] or b"\xff")
        for channel in range(4):
            out[channel::4] = lines.translate(bytes(table[channel::4]))
    elif colour == 2:
        for channel in range(3):
            out[channel::4] = lines[channel::3]
        if clear:
            key = bytes(clear[1:6:2])
            out[3::4] = bytes(0 if lines[i:i + 3] == key else 255 for i in range(0, 3 * count, 3))
    else:
        step, scale = CHANNELS[colour], 255 // ((1 << depth) - 1)
        grey = lines[::step]
        for channel in range(3):
            out[channel::4] = grey.translate(bytes(min(255, value * scale) for value in range(256)))
        if colour == 4:
            out[3::4] = lines[1::2]
        elif clear:
            out[3::4] = grey.translate(bytes(0 if value == clear[1] else 255 for value in range(256)))
    return width, height, bytes(out)


def png_file(width, height, pixels):
    """An RGBA picture as a PNG file."""
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    stride = 4 * width
    raw = b"".join(b"\0" + pixels[row * stride:(row + 1) * stride] for row in range(height))
    return (SIGNATURE + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))
