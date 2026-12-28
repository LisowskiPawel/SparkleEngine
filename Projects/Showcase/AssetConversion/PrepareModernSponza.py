"""Prepare one glTF from Intel's pinned Modern Sponza and Curtains exports."""

import hashlib
import json
from pathlib import Path

from .AtomicWrite import write_file_atomically


def read_export(root: Path, relative: str, expected_hash: str) -> dict:
    path = root / relative
    payload = path.read_bytes()
    if hashlib.sha256(payload).hexdigest() != expected_hash:
        raise ValueError(f"Unexpected Intel export revision: {path}")
    document = json.loads(payload)
    for collection in ("buffers", "images"):
        for item in document[collection]:
            dependency = path.parent / item["uri"]
            if not dependency.is_file():
                raise FileNotFoundError(dependency)
            item["uri"] = dependency.relative_to(root).as_posix()
    return document


def main() -> None:
    root = Path(__file__).resolve().parents[1] / "Assets/Meshes/ModernSponza"
    base = read_export(
        root, "Base/main_sponza/NewSponza_Main_glTF_003.gltf",
        "e04c4c540c74bdddcbd3f590a85c14119bfd5839702246a23b3a737c0cce2400",
    )
    curtains = read_export(
        root, "AddOns/Curtains/pkg_a_curtains/NewSponza_Curtains_glTF.gltf",
        "b56968aeb691970b63027ae3ffbb0d77f1d736e7bdace5c70be106d6dcfbb516",
    )
    collections = (
        "buffers", "bufferViews", "accessors", "samplers", "images", "textures",
        "materials", "meshes", "nodes",
    )
    offset = {name: len(base[name]) for name in collections}
    for view in curtains["bufferViews"]:
        view["buffer"] += offset["buffers"]
    for accessor in curtains["accessors"]:
        accessor["bufferView"] += offset["bufferViews"]
    for texture in curtains["textures"]:
        texture["source"] += offset["images"]
        texture["sampler"] += offset["samplers"]
    for material in curtains["materials"]:
        for properties in (material, material["pbrMetallicRoughness"]):
            for name, info in properties.items():
                if name.endswith("Texture"):
                    info["index"] += offset["textures"]
    for mesh in curtains["meshes"]:
        for primitive in mesh["primitives"]:
            primitive["indices"] += offset["accessors"]
            primitive["material"] += offset["materials"]
            for semantic in primitive["attributes"]:
                primitive["attributes"][semantic] += offset["accessors"]
    for node in curtains["nodes"]:
        node["mesh"] += offset["meshes"]

    base["scenes"][0]["nodes"].extend(index + offset["nodes"] for index in curtains["scenes"][0]["nodes"])
    for name in collections:
        base[name].extend(curtains[name])
    write_file_atomically(root / "ModernSponza.gltf", json.dumps(base, separators=(",", ":")).encode())


if __name__ == "__main__":
    main()
