# Showcase walkthrough

Open the source workspace in Sparkle Launcher. In **Quick Start**, select Editor or Game and D3D12 or Vulkan, then
start with **Empty** or [sync and cook a map](#preparation-and-notices) before choosing **Open**. Editor also offers **File > Open Level**. **File > Reload Level** restores
the saved level, and **Window > Settings > Reset rendering defaults** restores the rendering settings.

Use **Empty** to check startup and camera input without an imported map. Hold the right mouse button over the viewport to look. Use **WASD** or the arrow keys to move, **E/Space** to rise, **Q/C** to descend, **Shift** to move faster, and the wheel to adjust speed. **Esc** releases mouse look. **F11** or **Alt+Enter** switches between the window and borderless fullscreen.

Every scene has fifteen named cameras, from overviews to close-ups. In Editor they are ordinary camera objects: select one to
look through it, move or rename it, and save the level to keep the change. Game opens on the level's active camera. The
lamps are ordinary lights in the same way, with their intensity in candela, lumens or nits.

The slider in the viewport toolbar moves the sky and the sun or moon through the 24 hours of a day. In Game, hold **T** to let
the day pass. The hour is a setting, not part of a level, so every scene opens at the hour that was used last; Cornell Box
keeps its own sky. See how the engine [calculates the daylight](../../Engine/Source/GameFramework/Private/TimeOfDay/Daylight.cpp).

| Scene | What to look at |
| --- | --- |
| Empty | Move the camera and check startup and navigation with no imported geometry. |
| Cornell Box 2026 | Inspect the wall normal maps, scratched metal, ceramic recess and compact emitter inside the slatted pendant. The solid glass block reflects, bends and tints the light that passes it. |
| Sponza | Walk the classic atrium and compare arch silhouettes and repeating materials. This is the classic publisher scene and requires its own prepared assets. |
| Bistro: Exterior | Move between the storefronts and down the street to see how much geometry and material detail enters the view. Its buildings keep arriving for about a minute after the level opens. Use a fixed view when comparing cost. |
| Bistro: Interior Wine | Inspect the table settings and filled glasses under the interior lighting. The assigned materials give a separate workload from the exterior. |
| Modern Sponza | Inspect Intel's original atrium in daylight. |
| Cesium Man | Hold the camera still and watch the limbs and silhouette through a loop of the authored clip. |
| LPS Head | Import stops at the unsupported height map in the original OBJ material library. |
| Damaged Helmet | Move around the helmet to inspect how normal mapping and roughness change the highlights. |
| A Beautiful Game | Compare the highlights and layered materials across the black and white pieces. Some source material extensions have separate rendering qualification. |
| Ferris Wheel | Set the hour to 18.8 and let it run. The wheel, its cabins, the teacups and the swings turn, and about four thousand lamps are part of the meshes; every fourth lamp on the wheel withdraws for half a second, so a dark gap runs outwards. The scene is made for this project. |
| Brutalist Hall | Change the hour and follow the sun through the openings of a concrete hall. |
| Sun Temple | Walk from the shrine to the domed hall and compare marble, gilded bronze and the mosaic floor. Sixteen fire pits light the passages; the sky and the sun light the halls. The outside is built only around the terrace. |
| Abandoned Warehouse | Compare rust, rubble, wet floor and ivy in light from broken windows. |
| Kitchen | Import stops at an unsupported specular color map. The scene also names images missing from the pack. |
| Living Room | Change the hour and watch daylight fill the room through its windows. A floor lamp is on at night. |
| Zero-Day: Measure One | Follow the artist's own camera positions through a machine tunnel that glowing panels light alone. |
| Zero-Day: Measure Seven | Follow the artist's own camera positions through a machine hall that glowing panels light alone. The scene stands still, because its animation is not imported. Measure Seven took 280 to 331 seconds to open on one laptop with an RTX 5070 Ti, because its 10,740 mesh files are read one after another. |
| Zero-Day: Colored Lights | Compare the machine hall of Measure Seven under panels of many colors. |
| Campfire | Unsupported. The Stars material supplies four values for the three-component glTF emissive factor. |
| Stained Glass Lamp | Follow the light of two bulbs through colored glass, red gems and amber beads. Its own bulbs are the only light, so the hour changes nothing. |
| Glass Vase Flowers | Compare two ways to show glass in the photo studio of the Cornell Box. The left vase is alpha blended on purpose, the right one refracts. |
| Commercial Refrigerator | Look at rows of bottles through a lit glass door that reflects the same studio. |

For the Bistro walkthrough in D3D12 Game, restore the Game window as it opens. The launch checks passed at a 1280 × 800 viewport.

## Preparation and notices

**Sync checks the source files. Cooking checks compatibility.** The cooker reads the installed scenes together.
An unsupported input stops the batch. Keep publisher files intact. These levels currently block cooking when installed.

| Levels | First incompatible input |
| --- | --- |
| Cornell Box 2026, Commercial Refrigerator, Stained Glass Lamp | Iridescence or clearcoat |
| Kitchen, LPS Head | Specular color map or height map |
| Campfire | Four values in `emissiveFactor` |
| A Beautiful Game, Brutalist Hall | A tangent seam would require splitting a vertex |
| Damaged Helmet | Missing usable tangent frame for a normal map |
| Bistro Interior Wine | A quad on the Ice1 mesh |

FBX and OBJ meshes without UVs sample textures at `(0, 0)`. The Zero-Day accent textures are constant across all mip levels.
Normal maps still require UVs and a tangent frame.

The cooker preserves supplied mip levels and separates packed material channels. Uncompressed images stay uncompressed.
Expect higher memory use and different filtering for textures delivered without mipmaps.

In Quick Start, select a map and choose **Sync** when the action is available. Sync verifies the selected map’s files. [Ferris Wheel](#asset-layout) uses a local source folder. A fresh checkout cooks only **Empty** and the shared engine textures and skies.
After Sync, the action changes to **Open**. Quick Start shows what still needs preparation for the selected API or
scene. Use **Source** for maps with publisher links.

For source preparation, build the [Rider cook-tools preset](../../CMakePresets.json), then
run [CookContent.bat](../../CookContent.bat) from the repository root when Quick Start shows **Cook required**. The default profile is
`DevelopmentEditor`. For another profile, build the same tools in Rider for `DebugEditor` or `ShippingEditor`, then pass
that profile as the first argument. The script runs ShaderCompiler, texture cooking and installed scene cooking in order
and publishes under
`artifacts/rider-clang/dev/Projects/Showcase/Cooked/`. [SyncThirdParty.bat](../../SyncThirdParty.bat) handles pinned
dependencies only. Allow active builds and cooks to settle and close running products before
using [Clean.bat](../../Clean.bat). Level documents live under `Levels/<LevelId>/`.

In Editor, **File → Shaders** offers **Recompile Shaders** and **Recompile with Symbols**. Both invoke the matching
ShaderCompiler directly. Symbol exports go into `Cooked/ShaderSymbols` alongside the runtime shader directory. The
engine matches those exports to the cooked shaders during a diagnostic launch.

To inspect a frame, choose RenderDoc, PIX or Nsight Graphics under **GPU Capture** in the Launcher.
Use the capture button in the viewport to record the next frame. PIX needs D3D12. RenderDoc and Nsight Graphics
work with both APIs. Open the capture in the selected tool to inspect pass timings.

Every pass, resource and pipeline carries its name in builds with GPU validation, that is all but Shipping. Set
`r.FrameGraph.Diagnostics.MarkerVerbosity` to 2 for markers inside the passes, and use **Recompile with Symbols** to read HLSL in the tool.
Replays trace rays more slowly than the running engine, so compare the shares of their passes and take frame times from the engine.

For GPU crash debugging, build the selected product and `SparkleCookTools` in the `gpu-crash` variant. Run
`CookContent.bat DevelopmentEditor gpu-crash` to prepare its cooked content and shader symbols. Enable the Launcher
checkbox or pass `-gpucrashdebugging` to the diagnostic executable. Open engine-written dumps directly in Nsight
Graphics.

## Asset layout

[Showcase levels](Levels) own the data used by the Editor, Game and cooker. Keep the directory name,
level filename, Name and SceneAsset identical. Empty has no imported scene.

| File under `Levels/<Id>/` | Owner and purpose |
| --- | --- |
| `<Id>.level` | Authored cameras, lights, sky and scene identity. The Editor saves here. |
| `Scene.json` | Source path relative to `Assets/`, required animation and source texture conventions. |
| `Assets/` | Local publisher files. Git ignores this directory. |

For FBX and OBJ, set `specularTextureIsOrm` only when the publisher identifies the specular slot as packed
occlusion (red), roughness (green) and metallic (blue). An undeclared specular map stops import.
Set `normalMapYDown` for DirectX normal maps. Otherwise the importer keeps the supplied tangent frame.
glTF defines its own texture conventions. See the [Sun Temple recipe](Levels/SunTemple/Scene.json) for an FBX example.

[Launcher cards and packs](../../Tools/Launcher/SparkleLauncher/Assets/Levels) describe the previews and
downloads. [Shared packs](../../Tools/Launcher/SparkleLauncher/Assets/Shared) serve multiple maps.
Archive downloads reuse the Launcher cache outside the checkout. The cooker reads local sources only.
Remove a level’s `Assets/` folder to exclude it from the next cook. Removing its whole folder also
removes the authored level from discovery.

**Sync** preserves publisher files. [LPS Head](../../Tools/Launcher/SparkleLauncher/Assets/Levels/LPSHead/README.md)
uses the original OBJ and [Cornell Box](../../Tools/Launcher/SparkleLauncher/Assets/Levels/CornellBox/README.md)
uses the original glTF. Modern Sponza uses Intel's base scene. For
[Ferris Wheel](../../Tools/Launcher/SparkleLauncher/Assets/Levels/FerrisWheel/README.md), choose the folder
containing the original five files when prompted. There is no remote URL for this locally authored scene.

Review the [source notices](../../Tools/Launcher/SparkleLauncher/Assets/Levels/NOTICE.md),
[Launcher artwork](../../Tools/Launcher/SparkleLauncher/Assets/NOTICE.md), [Editor icons](../../Engine/Source/Editor/Assets/Icons/NOTICE.md)
and [shared skies](../../Engine/Assets/Textures/Sky/NOTICE.md) before distribution.
[ThirdParty](../../ThirdParty/README.md) contains the library and SDK recipes.

Start source inspection at the [Launcher entry](../../Tools/Launcher/SparkleLauncher/Private/main.cpp), [Editor entry](Source/EditorMain.cpp), or [Game entry](Source/GameMain.cpp).
