# LPS Head Conversion

The source is the `lpshead.zip` package from [Morgan McGuire's Computer Graphics Archive](https://casual-effects.com/g3d/data10/index.html). The Infinite Realities 3D head scan by Lee Perry-Smith is licensed under CC BY 3.0; the archive conversion was prepared by Morgan McGuire and Guedis Cardenas. Sync extracts the archive into `Assets/LPSHead/`.

[The LPS Head command](../AssetConversion/ConvertLPSHead.py) converts only `head.OBJ` geometry to one
atomically published local GLB 2.0 artifact. It verifies the exact publisher OBJ by SHA-256, preserves position/UV
seams, omits the zero-area quad, triangulates the remaining quads in authored order, flips the OBJ V texture coordinate
for glTF, and generates area-weighted normals shared across seams. The GLB references the publisher's
`lambertian.jpg` and uses a dielectric metallic-roughness baseline. The source bump maps remain in the
external pack.

The [mesh builder](../AssetConversion/LPSHeadMesh.py) reads the verified OBJ and reconstructs the triangle
mesh.
The [scene converter](../AssetConversion/LPSHeadGltf.py) packs the mesh with its material before the shared
[GLB encoder](../AssetConversion/Glb.py) writes the container bytes.
[AtomicWrite](../AssetConversion/AtomicWrite.py) replaces the accepted GLB after the new file is flushed and
closed.

Launcher Sync runs this command from the repository root after acquiring the LPS Head pack:

```powershell
python -m Projects.Showcase.AssetConversion.ConvertLPSHead
```

Expected conversion inventory:

- 9,223 indexed vertices after preserving position/UV seams;
- 17,682 triangles after deterministic quad triangulation;
- one zero-area source quad omitted;
- `LPSHead.glb` SHA-256: `32fd1871c7641aa567b0b481950e8905f09cc569d44664319f820ac7ace243f8`.

The source archive is pinned in `Projects/Showcase/Levels.json` by byte count and SHA-256. Re-run the conversion only
when that source identity or the conversion policy changes, then update the output hashes above and validate the cooked
scene before publishing the result.
