"""Prepare the pinned Cornell Box 2026 glTF for Showcase."""

import base64
import json
import struct
from hashlib import sha256
from pathlib import Path

from .CommandLine import parse_paths
from .Glb import encode_glb
from .AtomicWrite import write_file_atomically

SOURCE_NAME = "Cornell_Box_2026_Slatted_Pendant.gltf"
SOURCE_SHA256 = "4d0a0df4b5eb2ded72187094167c5b505e23e16a7d04bf03dc9bc0dc7f81d13b"
SUPPORTED_EXTENSIONS = {"KHR_materials_emissive_strength", "KHR_materials_ior"}


def weld_ceramic_vertices(document: dict, geometry: bytearray) -> None:
    ceramic = next(mesh for mesh in document["meshes"] if mesh["name"] == "Ceramic_Block_Recess")
    (primitive,) = ceramic["primitives"]
    accessors = document["accessors"]
    views = document["bufferViews"]
    attributes = [accessors[index] for index in primitive["attributes"].values()]
    # The pinned file stores each float attribute in a tightly packed buffer view.
    streams = []
    for attribute in attributes:
        view = views[attribute["bufferView"]]
        offset = view["byteOffset"]
        stride = 4 * int(attribute["type"][-1])
        streams.append((bytes(geometry[offset : offset + view["byteLength"]]), stride))

    unique_vertices: dict[tuple[bytes, ...], int] = {}
    remap = []
    for source_index in range(attributes[0]["count"]):
        vertex = tuple(stream[source_index * stride : (source_index + 1) * stride] for stream, stride in streams)
        remap.append(unique_vertices.setdefault(vertex, len(unique_vertices)))

    index_accessor = accessors[primitive["indices"]]
    index_view = views[index_accessor["bufferView"]]
    index_offset = index_view["byteOffset"]
    source_indices = struct.unpack_from(f"<{index_accessor['count']}I", geometry, index_offset)
    struct.pack_into(f"<{len(source_indices)}I", geometry, index_offset, *(remap[index] for index in source_indices))
    index_accessor.pop("min", None)
    index_accessor.pop("max", None)

    for stream_index, attribute in enumerate(attributes):
        view = views[attribute["bufferView"]]
        payload = b"".join(vertex[stream_index] for vertex in unique_vertices)
        start = view["byteOffset"]
        geometry[start : start + len(payload)] = payload
        view["byteLength"] = len(payload)
        attribute["count"] = len(unique_vertices)


def prepare_scene(source: Path, output: Path) -> None:
    source_bytes = source.read_bytes()
    if sha256(source_bytes).hexdigest() != SOURCE_SHA256:
        raise ValueError(f"Unexpected Cornell Box 2026 publisher file: {source}")

    document = json.loads(source_bytes)
    (buffer,) = document["buffers"]
    source_buffer = base64.b64decode(buffer.pop("uri").split(",", 1)[1], validate=True)
    document["asset"]["version"] = "2.0"
    document["extensionsUsed"] = [extension for extension in document["extensionsUsed"] if extension in SUPPORTED_EXTENSIONS]
    for material in document["materials"]:
        extensions = material.pop("extensions", {})
        supported = {name: value for name, value in extensions.items() if name in SUPPORTED_EXTENSIONS}
        if supported:
            material["extensions"] = supported

    # Keep the original PNG bytes as external textures for Sparkle's texture cooker.
    views = document["bufferViews"]
    textures: dict[str, bytes] = {}
    image_views = set()
    for image in document["images"]:
        view_index = image.pop("bufferView")
        image_views.add(view_index)
        view = views[view_index]
        offset = view["byteOffset"]
        image["uri"] = f"Textures/{image['name']}.png"
        textures[image["uri"]] = source_buffer[offset : offset + view["byteLength"]]

    geometry_view_indices = [index for index in range(len(views)) if index not in image_views]
    view_remap = {index: new_index for new_index, index in enumerate(geometry_view_indices)}
    document["bufferViews"] = [views[index] for index in geometry_view_indices]
    for accessor in document["accessors"]:
        accessor["bufferView"] = view_remap[accessor["bufferView"]]

    geometry = bytearray(source_buffer)
    weld_ceramic_vertices(document, geometry)
    binary = bytearray()
    for view in document["bufferViews"]:
        offset = view["byteOffset"]
        binary.extend(b"\0" * (-len(binary) % 4))
        view["byteOffset"] = len(binary)
        binary.extend(geometry[offset : offset + view["byteLength"]])

    buffer["byteLength"] = len(binary)
    scene = encode_glb(document, binary)
    for uri, payload in textures.items():
        write_file_atomically(output.parent / uri, payload)
    write_file_atomically(output, scene)


if __name__ == "__main__":
    source, output = parse_paths("CornellBox", SOURCE_NAME, __doc__, output_name="CornellBox2026")
    prepare_scene(source, output)
