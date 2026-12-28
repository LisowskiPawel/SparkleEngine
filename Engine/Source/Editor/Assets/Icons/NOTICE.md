# Sparkle Editor Icons

SparkleEditorIcons.ttf is a renamed subset of Font Awesome Free Solid 6.7.1. It contains the codepoints used by
EditorGlyphs.h and is distributed under the SIL Open Font License in SparkleEditorIcons.license.txt. The source font is from Font
Awesome revision 3447c58c6b3ff327b35171d866ec70c25c72f4ef.

When changing the icon set, subset the source font to the codepoints in EditorGlyphs.h and use the Sparkle Editor Icons
font family and SparkleEditorIcons PostScript name. The Showcase Editor build stages the font and its license together.

## External capture application icons

The files in ExternalTools/ are unchanged 32 × 32 top-down RGBA8 icons with straight alpha.
Unless noted below, they were extracted on 2026-10-10 using Windows ExtractIconEx index 0
(large icon) and Icon.ToBitmap. [EditorIconAssets.cmake](../../CMake/EditorIconAssets.cmake)
embeds their pixels in the editor. Application icons and trademarks remain the property of
their owners and identify the tools without endorsement.

| Asset | Installed application identity | Executable SHA-256 | RGBA SHA-256 |
| --- | --- | --- | --- |
| pix.rgba | Microsoft PIX 2603.25 / WinPix.exe | `87476b75a9c8ebf83f53720a4d1b4a6797741b961b0e015355f46ce17bc24887` | `a49c08432940af6ca2fa9fbb3263ecd3f4295d04c4a2d43069e3cd060f120adf` |
| renderdoc.rgba | RenderDoc 1.46 / qrenderdoc.exe | `c5e9d3f254d80a7649fbd9eae1c67618cb19278c603710370c220de469397277` | `30bb8d041ce1c1424bdff03705974e348c64476fee15bd1961e4371feb33b091` |
| nsight.rgba | Nsight Graphics 2026.3.1 / ngfx-ui.exe, extracted on 2026-12-28 | `d741e530f466ee87deaa764705fbb7cd588e390ae4a2fc2938e6e6a695bfa6dc` | `cd4747768f2b7596cc3276a356e19032868e278402736e214837b8760c00e4d5` |

Regenerate using the recorded tool identities and extraction route. Record the
source and pixel hashes and inspect the resulting native toolbar. DebugEditor
and DevelopmentEditor include the capture actions and icon collection.

For asset addition, lifetime and client usage, see the owning
[Editor icon button](../../Private/Icons/EditorIconButton.h).
