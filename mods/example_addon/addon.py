"""Example IGNIS addon skeleton."""
from ignis.addon import Addon


class ExampleAddon:
    name = "example_addon"
    version = "0.1.0"

    def on_load(self) -> None:
        print(f"[{self.name}] loaded")

    def on_unload(self) -> None:
        print(f"[{self.name}] unloaded")


# Instantiate so the loader can import and register it
addon: Addon = ExampleAddon()
