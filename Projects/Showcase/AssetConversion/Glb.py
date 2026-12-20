"""Encode a deterministic GLB 2.0 container."""

import json
import struct


def _chunk_parts(tag: bytes, payload: bytes | bytearray, pad: bytes) -> tuple[bytes, bytes | bytearray, bytes]:
    padding = pad * (-len(payload) % 4)
    header = struct.pack("<I4s", len(payload) + len(padding), tag)
    return header, payload, padding


def encode_glb(document: dict[str, object], binary: bytes | bytearray) -> bytes:
    json_payload = json.dumps(document, separators=(",", ":"), ensure_ascii=True, allow_nan=False).encode("utf-8")
    chunks = (*_chunk_parts(b"JSON", json_payload, b" "), *_chunk_parts(b"BIN\0", binary, b"\0"))
    length = 12 + sum(map(len, chunks))
    return b"".join((struct.pack("<4sII", b"glTF", 2, length), *chunks))
