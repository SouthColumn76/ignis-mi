"""CLI SPIR-V disassembly inspector — wraps spirv-cross / spirv-dis."""
from __future__ import annotations
import argparse
import subprocess
import shutil
from pathlib import Path
from ignis.utils import read_spirv


def disassemble(spv_path: Path, tool: str = "spirv-cross") -> str:
    if not shutil.which(tool):
        raise FileNotFoundError(f"'{tool}' not found on PATH")
    result = subprocess.run(
        [tool, "--vulkan-semantics", str(spv_path)],
        capture_output=True, text=True, check=True
    )
    return result.stdout


def main() -> None:
    parser = argparse.ArgumentParser(description="Inspect a SPIR-V shader")
    parser.add_argument("shader", type=Path)
    parser.add_argument("--tool", default="spirv-cross", choices=["spirv-cross", "spirv-dis"])
    args = parser.parse_args()

    read_spirv(args.shader)  # validate
    print(disassemble(args.shader, args.tool))


if __name__ == "__main__":
    main()
