# Showcase walkthrough

Open the source workspace in Sparkle Launcher. In **Quick Start**, select Editor or Game and D3D12 or Vulkan, then
select a supplied scene and choose **Open**. Editor also offers **File > Open Level**. **File > Reload Level** restores
the saved level, and **Window > Settings > Reset rendering defaults** restores the rendering settings.

Use **Empty** to check startup and camera input without an imported map. Hold the right mouse button over the viewport to look. Use **WASD** or the arrow keys to move, **E/Space** to rise, **Q/C** to descend, **Shift** to move faster, and the wheel to adjust speed. **Esc** releases mouse look. **F11** or **Alt+Enter** switches between the window and borderless fullscreen.

Every scene has fifteen named cameras, from overviews to close-ups. In Editor they are ordinary camera objects: select one to
look through it, move or rename it, and save the level to keep the change. Game opens on the level's active camera. The
lamps are ordinary lights in the same way, with their intensity in candela, lumens or nits.

The slider in the viewport toolbar moves the sky and the sun or moon through the 24 hours of a day. In Game, hold **T** to let
the day pass. The hour is a setting, not part of a level, so every scene opens at the hour that was used last; Cornell Box
keeps its own sky. [Time of day](../../Docs/Implementation/TimeOfDay.md) describes where the light comes from.

| Scene | What to look at |
| --- | --- |
| Empty | Move the camera and check startup and navigation with no imported geometry. |
| Cornell Box 2026 | Inspect the wall normal maps, scratched metal, ceramic recess and compact emitter inside the slatted pendant. The solid glass block reflects, bends and tints the light that passes it. |
| Sponza | Walk the classic atrium and compare arch silhouettes and repeating materials. This is the classic publisher scene and requires its own prepared assets. |
| Bistro: Exterior | Move between the storefronts and down the street to see how much geometry and material detail enters the view. Its buildings keep arriving for about a minute after the level opens. Use a fixed view when comparing cost. |
| Bistro: Interior Wine | Inspect the table settings and filled glasses under the interior lighting. The assigned materials give a separate workload from the exterior. |
| Modern Sponza | Inspect atrium lighting and the colorful curtains. |
| Cesium Man | Hold the camera still and watch the limbs and silhouette through a loop of the authored clip. |
| LPS Head | Inspect the lit and shadowed sides of the scan for skin shading and continuity across UV seams. |
| Damaged Helmet | Move around the helmet to inspect how normal mapping and roughness change the highlights. |
| A Beautiful Game | Compare the highlights and layered materials across the black and white pieces. Some source material extensions have separate rendering qualification. |
| Ferris Wheel | Set the hour to 18.8 and let it run. The wheel, its cabins, the teacups and the swings turn, and about four thousand lamps are part of the meshes; every fourth lamp on the wheel withdraws for half a second, so a dark gap runs outwards. The scene is made for this project. |
| Brutalist Hall | Change the hour and follow the sun through the openings of a concrete hall. |
| Sun Temple | Walk from the shrine to the domed hall and compare marble, gilded bronze and the mosaic floor. Sixteen fire pits light the passages; the sky and the sun light the halls. The outside is built only around the terrace. |
| Abandoned Warehouse | Compare rust, rubble, wet floor and ivy in light from broken windows. |
| Kitchen | Compare glass, steel, tiles and lacquer under two pendants and the strips below the cabinets. |
| Living Room | Change the hour and watch daylight fill the room through its windows. A floor lamp is on at night. |
| Zero-Day: Measure One | Follow the artist's own camera positions through a machine tunnel that glowing panels light alone. |
| Zero-Day: Measure Seven | Follow the artist's own camera positions through a machine hall that glowing panels light alone. The scene stands still, because its animation is not imported. Measure Seven took 280 to 331 seconds to open on one laptop with an RTX 5070 Ti, because its 10,740 mesh files are read one after another. |
| Zero-Day: Colored Lights | Compare the machine hall of Measure Seven under panels of many colors. |
| Campfire | Follow the light of a campfire over sand, dry grass and rocks, under the Milky Way. The model has no flames. The scene brings its own stars, so the hour changes nothing. |
| Stained Glass Lamp | Follow the light of two bulbs through colored glass, red gems and amber beads. Its own bulbs are the only light, so the hour changes nothing. |
| Glass Vase Flowers | Compare two ways to show glass in the photo studio of the Cornell Box. The left vase is alpha blended on purpose, the right one refracts. |
| Commercial Refrigerator | Look at rows of bottles through a lit glass door that reflects the same studio. |
| Diffuse Transmission Plant | Look at the two leaves with a firefly behind them: a tenth of its light passes. The studio of the Cornell Box is dimmed to about 5 lux, so the hour changes nothing. The glow takes the color of the leaf; the red color map of the publisher is not read. |

For the Bistro walkthrough in D3D12 Game, restore the Game window as it opens. The launch checks passed at a 1280 × 800 viewport.

## Preparation and notices

In Quick Start, select a map and choose **Sync** when the action is available. Sync acquires missing source content
where supported and selects that map for cooking. After Sync, the action changes to **Open**. Quick Start shows what
still needs preparation for the selected API or scene. Use **Source** for maps with publisher links.

For source preparation, build the [Rider cook-tools preset](../../CMakePresets.json), then
run [CookContent.bat](CookContent.bat) when Quick Start shows **Cook required**. The default profile is
`DevelopmentEditor`. For another profile, build the same tools in Rider for `DebugEditor` or `ShippingEditor`, then pass
that profile as the first argument. The script runs ShaderCompiler, texture cooking and selected scene cooking in order
and publishes under
`artifacts/rider-clang/dev/Projects/Showcase/Cooked/`. [SyncThirdParty.bat](../../SyncThirdParty.bat) handles pinned
dependencies only. Allow active builds and cooks to settle and close running products before
using [Clean.bat](../../Clean.bat). To exclude a previously synced scene from later cooks, set its `bSelected` field to
`false` in [Levels.json](Levels.json).

In Editor, **File → Shaders** offers **Recompile Shaders** and **Recompile with Symbols**. Both invoke the matching
ShaderCompiler directly. Symbol exports go into `Cooked/ShaderSymbols` alongside the runtime shader directory. The
engine matches those exports to the cooked shaders during a diagnostic launch.

To see what a frame costs, choose RenderDoc, PIX or Nsight Graphics under **GPU Capture** in the Launcher. The viewport then
shows a button of that tool, which captures the next frame. PIX needs D3D12; the other two work with both APIs. The same without
a click, with a report of the tool's replay beside the capture:

```powershell
Tools\Support\GpuCapture\CaptureFrame.ps1 -Tool RenderDoc -GraphicsApi Vulkan -Level BistroExterior
```

RenderDoc and PIX list every event with its pass and GPU time; for the times, PIX asks for an administrator or a member of the
Windows group Performance Log Users. Nsight Graphics measures the whole frame and compares its picture with the captured one.

Every pass, resource and pipeline carries its name in builds with GPU validation, that is all but Shipping. Set
`r.Diagnostics.MarkerVerbosity` to 2 for markers inside the passes, and use **Recompile with Symbols** to read HLSL in the tool.
Replays trace rays more slowly than the running engine, so compare the shares of their passes and take frame times from the engine.

For GPU crash debugging, build the selected product and `SparkleCookTools` in the `gpu-crash` variant. Run
`CookContent.bat DevelopmentEditor gpu-crash` to prepare its cooked content and shader symbols. Enable the Launcher
checkbox or pass `-gpucrashdebugging` to the diagnostic executable. Open engine-written dumps directly in Nsight
Graphics.

The catalog maps each level ID to `Levels/<id>.level` and lists scene source paths and required packs. Each pack defines
an HTTPS acquisition source and an owned extraction directory. Bistro shares one pinned archive across both levels, and
Classic Sponza uses a file manifest. Modern Sponza uses a prepared glTF with Intel's base atrium and Colorful Curtains
exports. Cornell Box 2026 cooks from its tracked GLB, PNG textures and EXR sky. LPS Head uses its tracked GLB and the
publisher's JPEG, with OBJ needed to regenerate the
GLB. [Catalog](Levels.json) · [Cornell Box 2026 conversion](Assets/Meshes/CornellBox/Conversion/README.md) · [LPS Head conversion](Assets/Meshes/LPSHead/Conversion/README.md)

The other synced scenes come as a pinned archive or, with a file manifest, file by file from one commit of the publisher's
repository.

Modern Sponza joins two of Intel's archives, the base atrium (3.99 GB) and the Colorful Curtains (0.79 GB). **Sync** downloads both and then runs [PrepareModernSponza.py](AssetConversion/PrepareModernSponza.py), which needs Python 3. The recipe checks both publisher glTF revisions and uses their existing buffers and textures. [Intel source packs](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html)

Start source inspection at the [Launcher entry](../../Tools/Launcher/SparkleLauncher/Private/main.cpp), [Editor entry](Source/EditorMain.cpp), or [Game entry](Source/GameMain.cpp). Use the [development setup](../../Docs/Engineering.md#rider-on-windows) to build the applications and cook their inputs.

| Content | Source and asset notices |
| --- | --- |
| Cornell Box 2026 and LPS Head | Carry the asset notices and conversion credits. [Cornell Box 2026 notice](Assets/Meshes/CornellBox/COPYRIGHT.txt) · [LPS Head notice](Assets/Meshes/LPSHead/COPYRIGHT.txt) |
| Cesium Man and A Beautiful Game | Carry the model notices, including the Cesium mark terms for the supplied character. [Cesium Man notice](Assets/Meshes/CesiumMan/COPYRIGHT.txt) · [A Beautiful Game notice](Assets/Meshes/ABeautifulGame/COPYRIGHT.txt). Changed here: each level adds a sun; the models are unchanged. |
| Classic Sponza | Keep model bytes, cooked derivatives and thumbnail out of public packages pending the publisher-terms review. [Acquisition and rights](Assets/Meshes/Sponza/README.md) |
| Bistro | Carry the acquired Bistro license and Amazon Lumberyard credit in any reviewed distribution. [NVIDIA ORCA](https://developer.nvidia.com/orca/amazon-lumberyard-bistro). Changed here: [glass, liquids and leaves](MaterialOverrides.json) and [level lights at the lamps](../../Docs/Implementation/ShowcaseLights.md). |
| Ferris Wheel | CC0 1.0, made for this engine. The script that generated the model is not part of the repository. [Scene notes](Assets/Meshes/FerrisWheel/README.md) |
| Brutalist Hall | MIT. Credit Advanced Micro Devices. [Cauldron-Media](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron-Media). Changed here: [the bulbs of the hanging lamps glow](MaterialOverrides.json). |
| Sun Temple | Non-commercial use only, shared alike: CC BY-NC-SA 4.0. Credit Epic Games. Keep its previews out of paid or commercial work. [NVIDIA ORCA](https://developer.nvidia.com/ue4-sun-temple). Changed here: [glow of the fire pits and rocks that are no metal](MaterialOverrides.json) and [level lights at the fires](../../Docs/Implementation/ShowcaseLights.md). |
| Abandoned Warehouse | CC BY 4.0. Credit denis_cliofas and, for the tank, TooManyDemons. [Cauldron-Media](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron-Media). Changed here: level lights added at the hanging lamps. |
| Kitchen | CC BY. Credit [Jay-Artist](https://blendswap.com/blend/5156) and Kate Anderson for the changes; glTF by [NVIDIA RTXPT-Assets](https://github.com/NVIDIA-RTX/RTXPT-Assets). Changed here: window panel hidden, wine glasses set as solid glass and vertex colors left out, all as in RTXPT, and level lights added at the lamps. |
| Living Room | CC BY 3.0. Credit Jay-Artist and the [McGuire Computer Graphics Archive](https://casual-effects.com/data/); glTF by [NVIDIA RTXPT-Assets](https://github.com/NVIDIA-RTX/RTXPT-Assets). Changed here: a level light added at the floor lamp. |
| Zero-Day | Carry the CC BY 4.0 license of the archive and credit Mike Winkelmann. [NVIDIA ORCA](https://developer.nvidia.com/orca/beeple-zero-day). Changed here: shown without its animation. |
| Campfire | MIT. Credit Advanced Micro Devices; the wood texture is CC0. [Cauldron-Media](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron-Media/). Changed here: the light of the fire has the size of a flame, and [rocks and plants keep their published roughness maps](MaterialOverrides.json). |
| Stained Glass Lamp | CC BY 4.0. Credit Eric Chadwick and Wayfair. [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/StainedGlassLamp). Changed here: [the bulbs and the glow of the glass add up to two real bulbs, and the baked light on the metal is off](MaterialOverrides.json). |
| Glass Vase Flowers | CC0 1.0. Vase by Eric Chadwick, flowers by Rico Cilliers. [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/GlassVaseFlowers) |
| Commercial Refrigerator | CC BY 4.0. Credit Eric Chadwick, Darmstadt Graphics Group, and Sean Thomas. [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/CommercialRefrigerator). Changed here: [its light is as bright as a lit sign](MaterialOverrides.json). |
| Diffuse Transmission Plant | CC BY 4.0. Credit Eric Chadwick, Darmstadt Graphics Group; original by Rico Cilliers, CC0. [glTF Sample Assets](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/DiffuseTransmissionPlant). |
| Modern Sponza | Use the acquired base and Curtains locally. Their archive notices describe narrower use terms than the download page. Keep the sources, derivatives and previews out of public packages pending reconciliation. [Intel GPU Research Samples](https://www.intel.com/content/www/us/en/developer/topic-technology/graphics-research/samples.html). Changed here: [window glass, lamp glass and bulbs](MaterialOverrides.json), with the values of Intel's own FBX file, and dirt decals that are no metal. |
| Damaged Helmet | Non-commercial use only: CC BY-NC 4.0. Credit theblueturtle_ for the model and ctxwing for the rebuild and the glTF conversion (CC BY 4.0). Keep it out of paid or commercial work. [Download page](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/edc7c9e67c639d230715049ee31f9a96a6babbbe/Models/DamagedHelmet) · [Damaged Helmet notice](Assets/Meshes/DamagedHelmet/COPYRIGHT.txt). Changed here: the [helmet's lights](MaterialOverrides.json) are brighter. |
| Launcher artwork | Review the terms of each picture. [Thumbnail attribution](Launcher/Thumbnails/README.md) |
