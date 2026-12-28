"""Deterministically convert the publisher's LPS Head OBJ geometry to glTF 2.0."""

from .CommandLine import parse_paths
from .LPSHeadGltf import build_glb
from .LPSHeadMesh import load_mesh
from .AtomicWrite import write_file_atomically


def main() -> None:
    source, output = parse_paths("LPSHead", "head.OBJ", __doc__)
    mesh = load_mesh(source)
    glb = build_glb(mesh)
    write_file_atomically(output, glb)


if __name__ == "__main__":
    main()
