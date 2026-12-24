"""Emit only file lengths and checksums, never game data."""
import sys
from pathlib import Path
from xml.etree import ElementTree


def generate(catalog, output):
    game = ElementTree.parse(catalog).find("./game[@name='dino']")
    if game is None or game.get("cloneof"):
        raise ValueError("Expected the dino parent set")
    entries = [(int(r.attrib["size"]), int(r.attrib["crc"], 16)) for r in game.findall("rom")]
    if len(entries) != 16 or len(set(entries)) != 16:
        raise ValueError("Unexpected dino catalog; review pilot requirements")
    if any(not 0 < size <= 524288 or not 0 <= crc <= 0xffffffff for size, crc in entries):
        raise ValueError("Invalid pilot entry")
    Path(output).write_text("".join(f"{{{size}u, 0x{crc:08x}u}},\n" for size, crc in entries), encoding="ascii")


if __name__ == "__main__":
    generate(*sys.argv[1:])
