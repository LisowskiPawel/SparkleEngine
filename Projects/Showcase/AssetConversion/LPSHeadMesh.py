"""Build the LPS Head's UV-seamed mesh with source-position smooth normals."""

from __future__ import annotations

import math
from collections.abc import Iterable
from dataclasses import dataclass
from itertools import chain


MINIMUM_NORMAL_LENGTH_SQUARED = 1.0e-16


def normalized(value: Iterable[float], context: str) -> tuple[float, float, float]:
    components = tuple(value)
    length = math.sqrt(sum(component * component for component in components))
    if not math.isfinite(length) or length <= 1.0e-8:
        raise ValueError(f"Normal has no usable direction for {context}.")
    return tuple(component / length for component in components)


def polygon_normal(vertices: Iterable[tuple[float, float, float]]) -> list[float]:
    normal = [0.0, 0.0, 0.0]
    remaining = iter(vertices)
    first = next(remaining)
    current = first
    for following in chain(remaining, (first,)):
        normal[0] += (current[1] - following[1]) * (current[2] + following[2])
        normal[1] += (current[2] - following[2]) * (current[0] + following[0])
        normal[2] += (current[0] - following[0]) * (current[1] + following[1])
        current = following
    return normal


@dataclass
class HeadMesh:
    positions: list[tuple[float, float, float]]
    normals: list[tuple[float, float, float]]
    texcoords: list[tuple[float, float]]
    indices: list[int]


class HeadMeshBuilder:
    """Borrow complete source streams and own interning and normal accumulation."""

    def __init__(
        self,
        source_positions: list[tuple[float, float, float]],
        source_texcoords: list[tuple[float, float]],
    ) -> None:
        self._source_positions = source_positions
        self._source_texcoords = source_texcoords
        self._positions: list[tuple[float, float, float]] = []
        self._texcoords: list[tuple[float, float]] = []
        self._indices: list[int] = []
        self._expanded_source_positions: list[int] = []
        self._vertex_indices: dict[tuple[int, float, float], int] = {}
        self._accumulated_normals = [[0.0, 0.0, 0.0] for _ in source_positions]

    def _expand_face(self, source_indices: list[tuple[int, int]]) -> list[int]:
        face: list[int] = []
        for position_index, texcoord_index in source_indices:
            texcoord = self._source_texcoords[texcoord_index]
            vertex_key = (position_index, texcoord[0], texcoord[1])
            vertex_index = self._vertex_indices.get(vertex_key)
            if vertex_index is None:
                vertex_index = len(self._positions)
                self._vertex_indices[vertex_key] = vertex_index
                self._positions.append(self._source_positions[position_index])
                self._texcoords.append(texcoord)
                self._expanded_source_positions.append(position_index)
            face.append(vertex_index)
        return face

    def append_face(self, source_indices: list[tuple[int, int]]) -> None:
        position_indices = [source_index[0] for source_index in source_indices]
        normal = polygon_normal(self._source_positions[index] for index in position_indices)
        if sum(component * component for component in normal) <= MINIMUM_NORMAL_LENGTH_SQUARED:
            return

        face = self._expand_face(source_indices)
        for position_index in position_indices:
            accumulator = self._accumulated_normals[position_index]
            for component in range(3):
                accumulator[component] += normal[component]

        for offset in range(1, len(face) - 1):
            self._indices.extend((face[0], face[offset], face[offset + 1]))

    def finish(self) -> HeadMesh:
        if not self._indices:
            raise ValueError("OBJ conversion produced no triangles.")

        normals = [normalized(self._accumulated_normals[position_index], f"source position {position_index + 1}") for position_index in self._expanded_source_positions]
        return HeadMesh(self._positions, normals, self._texcoords, self._indices)
