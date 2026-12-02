#!/usr/bin/env python3
"""Embed a text file in the firmware as a C string constant.

Usage: embed_text.py INPUT OUTPUT SYMBOL

Writes OUTPUT as a header defining `static const char SYMBOL[]` with the
file's contents, one C string literal per source line so the header stays
readable and diffable.
"""
import sys
from pathlib import Path


def c_literal(line: str) -> str:
    out = []
    for ch in line:
        code = ord(ch)
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\t":
            out.append("\\t")
        elif ch == "?":
            out.append("\\?")  # avoid trigraphs
        elif 0x20 <= code < 0x7F:
            out.append(ch)
        else:
            # UTF-8 bytes as octal escapes; octal stops after three digits,
            # so a following digit cannot be swallowed the way hex would be.
            out.extend("\\%03o" % b for b in ch.encode("utf-8"))
    return '"' + "".join(out) + '"'


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__, file=sys.stderr)
        return 2
    src, dst, symbol = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    text = src.read_text(encoding="utf-8")
    lines = text.splitlines(keepends=True) or [""]
    body = "\n".join("    " + c_literal(line) for line in lines)
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text(
        f"/* Generated from {src.name} by tools/embed_text.py; do not edit. */\n"
        f"#pragma once\n"
        f"static const char {symbol}[] =\n{body};\n",
        encoding="utf-8",
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
