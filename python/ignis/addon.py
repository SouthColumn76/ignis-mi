"""Addon registration and lifecycle management."""
from __future__ import annotations
from typing import Protocol, runtime_checkable


@runtime_checkable
class Addon(Protocol):
    name: str
    version: str

    def on_load(self) -> None: ...
    def on_unload(self) -> None: ...


_registry: dict[str, Addon] = {}


def register(addon: Addon) -> None:
    _registry[addon.name] = addon
    addon.on_load()


def unregister(name: str) -> None:
    if addon := _registry.pop(name, None):
        addon.on_unload()
