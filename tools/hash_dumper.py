"""Offline SPIR-V hash dumper — reads a directory of .spv files and prints hashes."""
from __future__ import annotations
import argparse
from pathlib import Path
from ignis.utils import read_spirv

try:
    import ignis as _ignis_native
    def _hash(data: bytes) -> int:
        return _ignis_native.hash_spirv(data)
except ImportError:
    import struct, xxhash  # type: ignore
    def _hash(data: bytes) -> int:  # type: ignore[misc]
        return xxhash.xxh64(data).intdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description="Dump SPIR-V hashes")
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()

    for spv in sorted(args.directory.glob("**/*.spv")):
        data = read_spirv(spv)
        print(f"{_hash(data):016x}  {spv}")


if __name__ == "__main__":
    main()
