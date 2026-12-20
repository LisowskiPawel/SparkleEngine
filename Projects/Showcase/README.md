# Showcase walkthrough

Open the source workspace in Sparkle Launcher. In **Quick Start**, select Editor or Game and D3D12 or Vulkan, then
select a supplied scene and choose **Open**. Editor also offers **File > Open Level**. **File > Reload Level** restores
the saved level, and **Window > Settings > Reset rendering defaults** restores the rendering settings.

Use **Empty** to check startup and camera input without an imported map. Hold the right mouse button over the viewport to look. Use **WASD** or the arrow keys to move, **E/Space** to rise, **Q/C** to descend, **Shift** to move faster, and the wheel to adjust speed. **Esc** releases mouse look. **F11** or **Alt+Enter** switches between the window and borderless fullscreen.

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

In Quick Start, select a map and choose **Sync** when the action is available. Sync acquires missing source content
where supported and selects that map for cooking. After Sync, the action changes to **Open**. Quick Start shows what
still needs preparation for the selected API or scene. Use **Source** for maps with publisher links.

For source preparation, build the [Rider cook-tools preset](../../CMakePresets.json), then run [CookContent.bat](CookContent.bat) when Quick Start shows **Cook required**. The default profile is `DevelopmentEditor`. For another profile, build the same tools in Rider for `DebugEditor` or `ShippingEditor`, then pass that profile as the first argument. The script runs ShaderCompiler, texture cooking and selected scene cooking in order and publishes under `artifacts/rider-clang/dev/Projects/Showcase/Cooked/`. [SyncThirdParty.bat](../../SyncThirdParty.bat) handles pinned dependencies only. Allow active builds and cooks to settle and close running products before using [Clean.bat](../../Clean.bat). To exclude a previously synced scene from later cooks, set its `Selected` field to `false` in [Levels.catalog](Levels.catalog).

In Editor, **File → Shaders** offers **Recompile Shaders** and **Recompile with Symbols**. Both invoke the matching
ShaderCompiler directly. Symbol exports go into `Cooked/ShaderSymbols` alongside the runtime shader directory. The
engine matches those exports to the cooked shaders during a diagnostic launch.

For GPU crash debugging, build the selected product and `SparkleCookTools` in the `gpu-crash` variant. Run
`CookContent.bat DevelopmentEditor gpu-crash` to prepare its cooked content and shader symbols. Enable the Launcher
checkbox or pass `-gpucrashdebugging` to the diagnostic executable. Open engine-written dumps directly in Nsight
Graphics.

The catalog maps each level ID to `Levels/<id>.level` and lists scene source paths and required packs. Each pack defines
an HTTPS acquisition source and an owned extraction directory. Bistro shares one pinned archive across both levels, and
Classic Sponza uses a file manifest. Modern Sponza uses a prepared glTF with Intel's base atrium and Colorful Curtains
exports. Cornell Box 2026 cooks from its tracked GLB, PNG textures and EXR sky. LPS Head uses its tracked GLB and the
publisher's JPEG, with OBJ needed to regenerate the
GLB. [Catalog](Levels.catalog) · [Cornell Box 2026 conversion](Assets/Meshes/CornellBox/Conversion/README.md) · [LPS Head conversion](Assets/Meshes/LPSHead/Conversion/README.md)

For Modern Sponza, extract Intel's `main_sponza.zip` into `Projects/Showcase/Assets/Meshes/ModernSponza/Base` and `pkg_a_curtains.zip` into `Projects/Showcase/Assets/Meshes/ModernSponza/AddOns/Curtains`. Run `python -m Projects.Showcase.AssetConversion.PrepareModernSponza` from the repository root before syncing the selection or cooking. The recipe checks both publisher glTF revisions and uses their existing buffers and textures. [Intel source packs](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html)

Start source inspection at the [Launcher entry](../../Tools/Launcher/SparkleLauncher/Private/main.cpp), [Editor entry](Private/EditorMain.cpp), or [Game entry](Private/GameMain.cpp). Use the [development setup](../../Docs/Engineering.md#rider-on-windows) to build the applications and cook their inputs.

| Content | Source and asset notices |
| --- | --- |
| Cornell Box 2026 and LPS Head | Carry the asset notices and conversion credits. [Cornell Box 2026 notice](Assets/Meshes/CornellBox/COPYRIGHT.txt) · [LPS Head notice](Assets/Meshes/LPSHead/COPYRIGHT.txt) |
| Cesium Man and A Beautiful Game | Carry the model notices, including the Cesium mark terms for the supplied character. [Cesium Man notice](Assets/Meshes/CesiumMan/COPYRIGHT.txt) · [A Beautiful Game notice](Assets/Meshes/ABeautifulGame/COPYRIGHT.txt) |
| Classic Sponza | Keep model bytes, cooked derivatives and thumbnail out of public packages pending the publisher-terms review. [Acquisition and rights](Assets/Meshes/Sponza/README.md) |
| Bistro | Carry the acquired Bistro license and Amazon Lumberyard credit in any reviewed distribution. [NVIDIA ORCA](https://developer.nvidia.com/orca/amazon-lumberyard-bistro) |
| Modern Sponza | Use the acquired base and Curtains locally. Their archive notices describe narrower use terms than the download page. Keep the sources, derivatives and previews out of public packages pending reconciliation. [Intel GPU Research Samples](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html) |
| Damaged Helmet and Launcher artwork | Review the separate model, texture and artwork terms and keep the existing export exclusions. [Model terms](https://github.com/KhronosGroup/glTF-Sample-Assets/blob/edc7c9e67c639d230715049ee31f9a96a6babbbe/Models/DamagedHelmet/LICENSE.md) · [Thumbnail attribution](Launcher/Thumbnails/README.md) |
