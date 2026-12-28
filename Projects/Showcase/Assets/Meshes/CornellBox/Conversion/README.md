# Cornell Box 2026 in Showcase

Sparkle opens the existing `CornellBox` level at the publisher's front camera. The GLB preserves the scene geometry, authored transforms and cameras. The scene uses the compact emissive cube inside the slatted shade, the original material PNGs and the Cornell Striped Studio EXR sky. [Publisher and reference renders](https://boksajak.github.io/blog/CornellBox2026) · [CC0 notice](../COPYRIGHT.txt)

The level adds a spherical direct-light proxy at the emissive cube's center for the real-time lighting path. Its radius clears the cube's corners and it gives nine tenths of the light that the cube's mean projected area and authored emission stand for. The material override leaves the cube the last tenth, so the lamp does not count twice.

The conversion writes glTF 2.0 metadata, externalizes the embedded PNGs for Sparkle's texture cooker and welds byte-identical ceramic vertices while preserving the ordered triangle attributes. It retains emissive strength and dielectric F0 from IOR. The renderer shades the glass block as an opaque dielectric and the metal with isotropic roughness. The publisher's transmission, volume and thin-film effects are unavailable in this Showcase rendering. The source glTF retains those material definitions.

Select **Cornell Box 2026** in Launcher and run the [Showcase content cook](../../../../CookContent.bat).
The [project texture request](../../../../TextureCookRequests.json) supplies the EXR and its linear HDR policy to the
same texture batch as material textures. Source paths are project-relative and output paths are relative to the cooked
texture root.

To regenerate the GLB and PNGs, download the publisher's glTF and run the converter from the repository root. The converter verifies the input SHA-256 before writing.

```powershell
$publisher = 'Projects/Showcase/Assets/Meshes/CornellBox/Publisher'
New-Item -ItemType Directory -Force $publisher | Out-Null
curl.exe -fL https://boksajak.github.io/files/cornell_box_2026/Cornell_Box_2026_Slatted_Pendant.gltf -o "$publisher/Cornell_Box_2026_Slatted_Pendant.gltf"
python -m Projects.Showcase.AssetConversion.ConvertCornellBox
```

The tracked EXR is the [unmodified publisher download](https://boksajak.github.io/files/cornell_box_2026/Cornell_Striped_Studio_4K.exr). Its SHA-256 is `e73fce9dd5ac7039e97d78671b8cee8dbfce4fcd76e168bfc8a2dc20a0e356b2`.
