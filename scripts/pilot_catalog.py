"""Emit only the reviewed titles with their file lengths and checksums, never game data."""
import re
import sys
from pathlib import Path
from xml.etree import ElementTree


def titles(path):
    rows = [[f.strip() for f in line.split("|")] for line in Path(path).read_text(encoding="ascii").splitlines()
            if line.strip() and not line.startswith("#")]
    for row in rows:
        if len(row) != 5 or not re.fullmatch(r"[a-z0-9]+", row[0]) or not re.fullmatch(r"[A-Za-z0-9, ]+", row[1]):
            raise ValueError(f"Invalid title: {row}")
        if not re.fullmatch(r"[1-9][0-9]*", row[2]) or not re.fullmatch(r"[1-9][0-9]*", row[3]) or row[4] != "offline":
            raise ValueError(f"Invalid title: {row}")
    if not rows or len({r[0] for r in rows}) != len(rows):
        raise ValueError("No titles, or one named twice")
    return rows


def generate(catalog, listed, output):
    root = ElementTree.parse(catalog)
    parts, table = "", ""
    for name, revision, count, version, _ in titles(listed):
        game = root.find(f"./game[@name='{name}']")
        if game is None or game.get("cloneof"):
            raise ValueError(f"Expected the {name} parent set")
        if not game.findtext("description", "").endswith(f"({revision})"):
            raise ValueError(f"{name} is not {revision} in the catalog")
        entries = [(int(r.attrib["size"]), int(r.attrib["crc"], 16)) for r in game.findall("rom")]
        if len(entries) != int(count) or len(set(entries)) != int(count):
            raise ValueError(f"Unexpected {name} catalog; review pilot requirements")
        if any(not 0 < size <= 524288 or not 0 <= crc <= 0xffffffff for size, crc in entries):
            raise ValueError(f"Invalid {name} entry")
        rows = "".join(f"    {{{size}u, 0x{crc:08x}u}},\n" for size, crc in entries)
        parts += f"inline constexpr Part {name}_parts[] = {{\n{rows}}};\n"
        table += f'    {{"{name}", "{revision}", {version}, {name}_parts, {count}}},\n'
    Path(output).write_text(f"{parts}inline constexpr Title titles[] = {{\n{table}}};\n", encoding="ascii")


if __name__ == "__main__":
    generate(*sys.argv[1:])
