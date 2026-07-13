"""Runtime context exposed to addons and migration tools."""
from __future__ import annotations
from dataclasses import dataclass, field
from pathlib import Path


@dataclass
class IgnisContext:
    mod_dir: Path = Path("mods")
    log_dir: Path = Path("logs")
    developer_mode: bool = False
    active_game: str = ""
    frame_index: int = 0
    extra: dict = field(default_factory=dict)
