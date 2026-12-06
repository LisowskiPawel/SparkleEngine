# Showcase walkthrough

Open the prepared workspace in Sparkle Launcher. For an extracted inspection bundle, follow the [bundle guide](../../CMake/Packaging/README.md) and open `LaunchSparkle.cmd` from the extracted folder. In **Quick Start**, select Editor or Game and D3D12 or Vulkan, then open a supplied scene from its card. Editor also offers **File > Open Level**. **File > Reload Level** restores the saved level, and **Window > Settings > Reset rendering defaults** restores the rendering settings.

The workspace starts with **Empty** selected for preparation and as the direct Editor/Game startup level. That gives you a quick check of startup and camera input before loading a scene. Hold the right mouse button over the viewport to look. Use **WASD** or the arrow keys to move, **E/Space** to rise, **Q/C** to descend, **Shift** to move faster, and the wheel to adjust speed. **Esc** releases mouse look. **F11** or **Alt+Enter** switches between the window and borderless fullscreen.

| Scene | What to look at |
| --- | --- |
| Empty | Move the camera and check startup and navigation with no imported geometry. |
| Cornell Box 2026 | Inspect the wall normal maps, scratched metal, ceramic recess and compact emitter inside the slatted pendant. The glass block uses opaque shading in Sparkle. |
| Sponza | Walk the classic atrium and compare arch silhouettes and repeating materials. This is the classic publisher scene and requires its own prepared assets. |
| Bistro: Exterior | Move between the storefronts and down the street to see how much geometry and material detail enters the view. Use a fixed view when comparing cost. |
| Bistro: Interior Wine | Inspect the table settings and filled glasses under the interior lighting. The assigned materials give a separate workload from the exterior. |
| Modern Sponza | Inspect atrium lighting and the colorful curtains. |
| Cesium Man | Hold the camera still and watch the limbs and silhouette through a loop of the authored clip. |
| LPS Head | Inspect the lit and shadowed sides of the scan for skin shading and continuity across UV seams. |
| Damaged Helmet | Move around the helmet to inspect how normal mapping and roughness change the highlights. |
| A Beautiful Game | Compare the highlights and layered materials across the black and white pieces. Some source material extensions have separate rendering qualification. |

For the Bistro walkthrough in D3D12 Game, restore the Game window as it opens. The launch checks passed at a 1280 × 800 viewport.

## Preparation and notices

Use the prepared outputs supplied with the workspace for the walkthrough. To rebuild them in a source checkout, select the desired scenes in Launcher, run **Sync Levels** for external inputs, and then cook the selected content. The catalog owns the exact source paths, archive identities and required packs. Bistro shares one pack across both levels. Modern Sponza uses a prepared glTF with Intel's base atrium and Colorful Curtains exports. Cornell Box 2026 cooks from its tracked GLB, PNG textures and EXR sky. LPS Head uses its tracked GLB and the publisher's JPEG, with OBJ needed to regenerate the GLB. [Catalog](Levels.catalog) · [Cornell Box 2026 conversion](Assets/Meshes/CornellBox/Conversion/README.md) · [LPS Head conversion](Assets/Meshes/LPSHead/Conversion/README.md)

For Modern Sponza, extract Intel's `main_sponza.zip` into `Projects/Showcase/Assets/Meshes/ModernSponza/Base` and `pkg_a_curtains.zip` into `Projects/Showcase/Assets/Meshes/ModernSponza/AddOns/Curtains`. Run `python -m Projects.Showcase.AssetConversion.PrepareModernSponza` from the repository root before syncing the selection or cooking. The recipe checks both publisher glTF revisions and uses their existing buffers and textures. [Intel source packs](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html)

Start source inspection at the [Launcher entry](../../Tools/Launcher/SparkleLauncher/Private/main.cpp), [Editor entry](Private/EditorMain.cpp), or [Game entry](Private/GameMain.cpp). Follow the [build and delivery procedure](../../Docs/Implementation/PortfolioReduction/09_BuildPackaging.md#existing-packaging-and-publication-constraints) to reproduce an archive from a matching checkout.

The catalog guides local preparation. Each distribution uses its reviewed file inventory to record the prepared scene set. Include only explicitly reviewed source, cooked and preview files in public exports and carry their applicable notices.

| Content | Notice and export boundary |
| --- | --- |
| Cornell Box 2026 and LPS Head | Carry the asset notices and conversion credits. [Cornell Box 2026 notice](Assets/Meshes/CornellBox/COPYRIGHT.txt) · [LPS Head notice](Assets/Meshes/LPSHead/COPYRIGHT.txt) |
| Cesium Man and A Beautiful Game | Carry the model notices, including the Cesium mark terms for the supplied character. [Cesium Man notice](Assets/Meshes/CesiumMan/COPYRIGHT.txt) · [A Beautiful Game notice](Assets/Meshes/ABeautifulGame/COPYRIGHT.txt) |
| Classic Sponza | Keep model bytes, cooked derivatives and thumbnail out of public packages pending the publisher-terms review. [Acquisition and rights](Assets/Meshes/Sponza/README.md) |
| Bistro | Carry the acquired Bistro license and Amazon Lumberyard credit in any reviewed distribution. [NVIDIA ORCA](https://developer.nvidia.com/orca/amazon-lumberyard-bistro) |
| Modern Sponza | Use the acquired base and Curtains locally. Their archive notices describe narrower use terms than the download page. Keep the sources, derivatives and previews out of public packages pending reconciliation. [Intel GPU Research Samples](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html) |
| Damaged Helmet and Launcher artwork | Review the separate model, texture and artwork terms and keep the existing export exclusions. [Model terms](https://github.com/KhronosGroup/glTF-Sample-Assets/blob/edc7c9e67c639d230715049ee31f9a96a6babbbe/Models/DamagedHelmet/LICENSE.md) · [Thumbnail attribution](Launcher/Thumbnails/README.md) |
