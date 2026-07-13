"""Shared utilities for IGNIS Python layer."""
from __future__ import annotations
from pathlib import Path
import struct


def read_spirv(path: Path) -> bytes:
    data = path.read_bytes()
    if len(data) % 4 != 0:
        raise ValueError(f"SPIR-V file size must be a multiple of 4: {path}")
    magic = struct.unpack_from("<I", data)[0]
    if magic != 0x07230203:
        raise ValueError(f"Not a valid SPIR-V file (bad magic): {path}")
    return data


def write_spirv(path: Path, data: bytes) -> None:
    path.write_bytes(data)
