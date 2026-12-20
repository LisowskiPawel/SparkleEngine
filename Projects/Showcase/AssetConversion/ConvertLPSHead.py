"""Deterministically convert the publisher's LPS Head OBJ geometry to glTF 2.0."""

from .CommandLine import parse_paths
from .LPSHeadGltf import build_glb
from .LPSHeadMesh import load_mesh
from .Publication import publish_conversion


def main() -> None:
    source, output = parse_paths("LPSHead", "head.OBJ", __doc__)
    mesh = load_mesh(source)
    glb = build_glb(mesh)
    publish_conversion(output, glb)


if __name__ == "__main__":
    main()
