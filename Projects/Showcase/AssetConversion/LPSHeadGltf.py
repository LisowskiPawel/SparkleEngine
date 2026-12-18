"""Map the LPS Head mesh to its retained textured dielectric glTF scene."""

from __future__ import annotations

import math
import struct

from .Glb import encode_glb
from .LPSHeadMesh import HeadMesh


ASSET_METADATA = {
    "copyright": "Infinite Realities / Lee Perry-Smith, CC BY 3.0",
    "generator": "SparkleEngine deterministic LPS Head OBJ-to-glTF conversion",
    "version": "2.0",
}


def build_scene(primitive: dict[str, object]) -> dict[str, object]:
    return {
        "images": [{"uri": "Publisher/lambertian.jpg"}],
        "materials": [
            {
                "name": "LPS Head Skin Baseline",
                "pbrMetallicRoughness": {
                    "baseColorTexture": {"index": 0},
                    "metallicFactor": 0.0,
                    "roughnessFactor": math.sqrt(2.0 / 7.0),
                },
            }
        ],
        "meshes": [{"name": "LPS Head", "primitives": [primitive]}],
        "nodes": [{"mesh": 0, "name": "LPS Head"}],
        "samplers": [{"magFilter": 9729, "minFilter": 9987, "wrapS": 10497, "wrapT": 10497}],
        "scene": 0,
        "scenes": [{"name": "LPS Head", "nodes": [0]}],
        "textures": [{"sampler": 0, "source": 0}],
    }


def vector_bounds(vectors: list[tuple[float, ...]]) -> tuple[list[float], list[float]]:
    component_count = len(vectors[0])
    minimum = [min(vector[component] for vector in vectors) for component in range(component_count)]
    maximum = [max(vector[component] for vector in vectors) for component in range(component_count)]
    return minimum, maximum


def _pack_vectors(vectors: list[tuple[float, ...]], component_count: int, vertex_count: int) -> bytes:
    if len(vectors) != vertex_count or any(len(vector) != component_count for vector in vectors):
        raise ValueError(f"Vertex stream must contain {vertex_count} vectors of {component_count} components.")
    if any(not math.isfinite(component) for vector in vectors for component in vector):
        raise ValueError("Vertex stream contains non-finite components.")

    flat_values = (component for vector in vectors for component in vector)
    try:
        return struct.pack(f"<{vertex_count * component_count}f", *flat_values)
    except OverflowError as error:
        raise ValueError("Vertex stream exceeds the float32 range.") from error


def build_glb(mesh: HeadMesh) -> bytes:
    vertex_count = len(mesh.positions)
    if not vertex_count:
        raise ValueError("Primitive has no vertices.")
    if not mesh.indices or len(mesh.indices) % 3:
        raise ValueError("Primitive must contain complete triangles.")
    if any(index < 0 or index >= vertex_count for index in mesh.indices):
        raise ValueError("Primitive index is outside its vertex streams.")

    positions = _pack_vectors(mesh.positions, 3, vertex_count)
    normals = _pack_vectors(mesh.normals, 3, vertex_count)
    texcoords = _pack_vectors(mesh.texcoords, 2, vertex_count)
    index_count = len(mesh.indices)
    indices = struct.pack(f"<{index_count}I", *mesh.indices)
    position_min, position_max = vector_bounds(mesh.positions)
    texcoord_min, texcoord_max = vector_bounds(mesh.texcoords)
    accessors = [
        {"bufferView": 0, "componentType": 5126, "count": vertex_count, "max": position_max, "min": position_min, "type": "VEC3"},
        {"bufferView": 1, "componentType": 5126, "count": vertex_count, "type": "VEC3"},
        {"bufferView": 2, "componentType": 5126, "count": vertex_count, "max": texcoord_max, "min": texcoord_min, "type": "VEC2"},
        {"bufferView": 3, "componentType": 5125, "count": index_count, "type": "SCALAR"},
    ]

    binary = bytearray()
    views = []
    for payload, target in ((positions, 34962), (normals, 34962), (texcoords, 34962), (indices, 34963)):
        views.append({"buffer": 0, "byteLength": len(payload), "byteOffset": len(binary), "target": target})
        binary.extend(payload)

    primitive = {"attributes": {"NORMAL": 1, "POSITION": 0, "TEXCOORD_0": 2}, "indices": 3, "material": 0, "mode": 4}
    document = {
        "accessors": accessors,
        "asset": ASSET_METADATA,
        "bufferViews": views,
        "buffers": [{"byteLength": len(binary)}],
        **build_scene(primitive),
    }
    return encode_glb(document, binary)
