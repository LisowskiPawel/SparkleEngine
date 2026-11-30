"""Deterministically convert the publisher's original Cornell Box OBJ to glTF 2.0."""

from .CommandLine import parse_paths
from .CornellBoxObj import load_source
from .CornellBoxGltf import build_glb
from .Publication import publish_conversion


def main() -> None:
    source, output = parse_paths("CornellBox", "CornellBox-Original.obj", __doc__)
    materials, primitives = load_source(source)
    glb = build_glb(materials, primitives)
    publish_conversion(output, glb)


if __name__ == "__main__":
    main()
