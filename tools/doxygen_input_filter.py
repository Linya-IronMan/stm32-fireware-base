#!/usr/bin/env python3
"""Convert mixed UTF-8 and GBK project sources to UTF-8 for Doxygen."""

from pathlib import Path
import sys


def main() -> int:
    if len(sys.argv) < 2:
        print("Doxygen input filter expects a source-file path.", file=sys.stderr)
        return 2

    source_path = Path(sys.argv[-1])
    source_bytes = source_path.read_bytes()

    for encoding in ("utf-8-sig", "gbk"):
        try:
            source_text = source_bytes.decode(encoding)
        except UnicodeDecodeError:
            continue

        sys.stdout.buffer.write(source_text.encode("utf-8"))
        return 0

    print(f"Unable to decode {source_path} as UTF-8 or GBK.", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
