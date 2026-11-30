"""Resolve the source/output request for an explicit Showcase asset conversion."""

from __future__ import annotations

import argparse
from pathlib import Path


def parse_paths(asset_name: str, source_name: str, description: str, *, output_name: str | None = None) -> tuple[Path, Path]:
    asset_directory = Path(__file__).resolve().parents[1] / "Assets" / "Meshes" / asset_name
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument(
        "--source",
        type=Path,
        default=asset_directory / "Publisher" / source_name,
        help=f"Path to the publisher's {source_name} file.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=asset_directory / f"{output_name or asset_name}.glb",
        help="Path for the generated GLB artifact.",
    )
    arguments = parser.parse_args()
    output = arguments.output.resolve()
    if output.suffix.lower() != ".glb":
        parser.error("--output must end in .glb")
    return arguments.source.resolve(), output
