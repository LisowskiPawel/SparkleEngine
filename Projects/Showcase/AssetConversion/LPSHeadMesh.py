"""Reconstruct the pinned head's position-smoothed, UV-split triangle mesh."""

from dataclasses import dataclass
from hashlib import sha256
from itertools import pairwise
from math import sqrt
from pathlib import Path

SOURCE_SHA256 = "762544f36d38048ac1ea6ff3f2438171d516d32c44d126756664d0fccbbe1553"


@dataclass
class HeadMesh:
    positions: list[tuple[float, ...]]
    normals: list[tuple[float, ...]]
    texcoords: list[tuple[float, float]]
    indices: list[int]


def read_publisher_obj(source: Path) -> tuple[list[tuple[float, ...]], list[tuple[float, float]], list[list[tuple[int, int]]]]:
    payload = source.read_bytes()
    if sha256(payload).hexdigest() != SOURCE_SHA256:
        raise ValueError(f"Unexpected LPS Head publisher file: {source}")

    positions = []
    texcoords = []
    quads = []
    for line in payload.decode("utf-8").splitlines():
        keyword, _, fields = line.partition(" ")
        if keyword == "v":
            positions.append(tuple(map(float, fields.split())))
        elif keyword == "vt":
            u, v = map(float, fields.split())
            texcoords.append((u, 1.0 - v))
        elif keyword == "f":
            quad = []
            for corner in fields.split():
                position, texcoord = map(int, corner.split("/"))
                quad.append((position - 1, texcoord - 1))
            quads.append(quad)
    return positions, texcoords, quads


def polygon_normal(vertices: list[tuple[float, ...]]) -> list[float]:
    normal = [0.0, 0.0, 0.0]
    for current, following in pairwise([*vertices, vertices[0]]):
        normal[0] += (current[1] - following[1]) * (current[2] + following[2])
        normal[1] += (current[2] - following[2]) * (current[0] + following[0])
        normal[2] += (current[0] - following[0]) * (current[1] + following[1])
    return normal


def load_mesh(source: Path) -> HeadMesh:
    positions, texcoords, quads = read_publisher_obj(source)
    accumulated = [[0.0, 0.0, 0.0] for _ in positions]
    vertices = {}
    indices = []
    for quad in quads:
        normal = polygon_normal([positions[position] for position, _ in quad])
        if sum(component * component for component in normal) <= 1.0e-16:
            continue
        face = []
        for position, texcoord in quad:
            for component, value in enumerate(normal):
                accumulated[position][component] += value
            face.append(vertices.setdefault((position, *texcoords[texcoord]), len(vertices)))
        a, b, c, d = face
        indices.extend((a, b, c, a, c, d))

    mesh = HeadMesh([], [], [], indices)
    for position, u, v in vertices:
        normal = accumulated[position]
        length = sqrt(sum(component * component for component in normal))
        mesh.positions.append(positions[position])
        mesh.normals.append(tuple(component / length for component in normal))
        mesh.texcoords.append((u, v))
    return mesh
