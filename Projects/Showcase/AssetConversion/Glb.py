"""Encode a deterministic GLB 2.0 container."""

import json
import struct


GLB_MAGIC = 0x46546C67
GLB_VERSION = 2
GLB_JSON_CHUNK = 0x4E4F534A
GLB_BINARY_CHUNK = 0x004E4942


def encode_glb(document: dict[str, object], binary: bytes | bytearray) -> bytes:
    json_chunk = json.dumps(document, separators=(",", ":"), ensure_ascii=True, allow_nan=False).encode("utf-8")
    json_chunk += b" " * ((-len(json_chunk)) % 4)
    binary_padding = b"\x00" * ((-len(binary)) % 4)
    binary_length = len(binary) + len(binary_padding)
    total_length = 12 + 8 + len(json_chunk) + 8 + binary_length
    return b"".join(
        (
            struct.pack("<III", GLB_MAGIC, GLB_VERSION, total_length),
            struct.pack("<II", len(json_chunk), GLB_JSON_CHUNK),
            json_chunk,
            struct.pack("<II", binary_length, GLB_BINARY_CHUNK),
            binary,
            binary_padding,
        )
    )
