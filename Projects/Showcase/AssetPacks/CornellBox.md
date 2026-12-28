# Cornell Box 2026 in Showcase

Sparkle opens the existing `CornellBox` level at the publisher's front camera. The GLB preserves the scene geometry, authored transforms and cameras. The scene uses the compact emissive cube inside the slatted shade, the original material PNGs and the Cornell Striped Studio EXR sky. [Publisher and reference renders](https://boksajak.github.io/blog/CornellBox2026) · [CC0 notice](CornellBox.copyright.txt)

The level adds a spherical direct-light proxy at the emissive cube's center for the real-time lighting path. Its radius clears the cube's corners and it gives nine tenths of the light that the cube's mean projected area and authored emission stand for. The material override leaves the cube the last tenth, so the lamp does not count twice.

The conversion writes glTF 2.0 metadata, externalizes the embedded PNGs for Sparkle's texture cooker and welds byte-identical ceramic vertices while preserving the ordered triangle attributes. It retains emissive strength and dielectric F0 from IOR. The renderer shades the glass block as an opaque dielectric and the metal with isotropic roughness. The publisher's transmission, volume and thin-film effects are unavailable in this Showcase rendering. The source glTF retains those material definitions.

Choose **Sync** on **Cornell Box 2026** in Launcher, then run the [Showcase content cook](../CookContent.bat).
Sync downloads the [publisher glTF](CornellBox.files) into `Assets/CornellBox/Source/` and runs
[ConvertCornellBox](../AssetConversion/ConvertCornellBox.py) to generate the GLB and PNGs locally.
The separate [studio sky pack](CornellStudio.files) installs the EXR in the Studio subdirectory of each requesting level. The [project texture request](../TextureCookRequests.json) sets its linear HDR policy.
