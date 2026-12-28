# External Capture Application Icons

Editor icon catalog artwork, not tool runtime dependencies. Each file is an unchanged
32x32 top-down, unpremultiplied RGBA8 application icon (4096 bytes), extracted on
2026-10-10 using Windows ExtractIconEx index 0/large icon and Icon.ToBitmap.
[EditorIconAssets.cmake](../../../CMake/EditorIconAssets.cmake) declares the capture icons and embeds their pixels in
the
private catalog. EditorIconButton owns their atlas resources. Application icons and trademarks remain the
property of
their respective owners and identify the external tool without endorsement.

| Asset | Installed application identity | Executable SHA-256 | RGBA SHA-256 |
| --- | --- | --- | --- |
| pix.rgba | Microsoft PIX 2603.25 / WinPix.exe | `87476b75a9c8ebf83f53720a4d1b4a6797741b961b0e015355f46ce17bc24887` | `a49c08432940af6ca2fa9fbb3263ecd3f4295d04c4a2d43069e3cd060f120adf` |
| renderdoc.rgba | RenderDoc 1.46 / qrenderdoc.exe | `c5e9d3f254d80a7649fbd9eae1c67618cb19278c603710370c220de469397277` | `30bb8d041ce1c1424bdff03705974e348c64476fee15bd1961e4371feb33b091` |
| nsight.rgba | Nsight Graphics 2026.3.1 / ngfx-ui.exe, extracted on 2026-12-28 | `d741e530f466ee87deaa764705fbb7cd588e390ae4a2fc2938e6e6a695bfa6dc` | `cd4747768f2b7596cc3276a356e19032868e278402736e214837b8760c00e4d5` |

Regenerate using the recorded tool identities and extraction route. Record the
source and pixel hashes and inspect the resulting native toolbar. DebugEditor
and DevelopmentEditor include the capture actions and icon collection.

For asset addition, lifetime and client usage, see the owning
[Editor icon button](../../../Private/Icons/EditorIconButton.h).
