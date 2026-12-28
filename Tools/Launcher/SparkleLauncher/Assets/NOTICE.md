# Sparkle Launcher artwork

The Launcher embeds its interface artwork from Ui/ and its level cards from Thumbnails/.
Paweł Lisowski confirmed on 2026-10-11 that the Quick Start banner (ShowcaseHero.png)
is his original work for Sparkle, distributed under the repository's MIT license.

## Level thumbnails

Name card artwork after the level ID, for example `Empty.png` or `CesiumMan.jpg`. The Launcher embeds these
images as Qt resources. A level without a bundled preview uses the placeholder. The development-only Sponza
preview is excluded from the bundle.

Cards crop the original artwork to fit. Engine captures are 744 × 768. Generated derivatives
are listed below. No artwork is downloaded at runtime. The original source terms apply.

| Thumbnail | Source | Attribution / license summary |
|---|---|---|
| `Empty.png` | Sparkle artwork | Drawn for the Empty level. |
| `DamagedHelmet.jpg` | Generated launcher derivative of the [Khronos glTF Sample Asset](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/DamagedHelmet) preview | Preserves the sample's helmet identity while rebuilding the low-resolution preview as a detailed PBR studio render. Credits for ctxwing and theblueturtle_ appear in the [CC BY 4.0 and CC BY-NC 4.0 notices](https://github.com/KhronosGroup/glTF-Sample-Assets/blob/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/DamagedHelmet/LICENSE.md). |
| `LPSHead.jpg` | Sparkle Game D3D12 capture | [Infinite Realities 3D head scan](https://casual-effects.com/g3d/data10/index.html) by Lee Perry-Smith, CC BY 3.0; archive conversion by Morgan McGuire and Guedis Cardenas. |
| `CornellBox.jpg` | Sparkle Game D3D12 capture | [Cornell Box 2026](https://boksajak.github.io/blog/CornellBox2026) by Jakub Bokšanský, CC0 1.0. |
| `CesiumMan.jpg` | Generated launcher derivative of the [Khronos glTF Sample Asset](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/CesiumMan) preview | Preserves the character, palette, proportions, and walking pose while rebuilding the low-resolution preview. Cesium, CC BY 4.0 with [trademark limitations](https://github.com/KhronosGroup/glTF-Sample-Assets/blob/6927e3f720516e33929f0361d564a2c075f4b3d2/LICENSES/LicenseRef-LegalMark-Cesium.txt). |
| `ABeautifulGame.jpg` | Sparkle Game D3D12 capture | [A Beautiful Game](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/ABeautifulGame). Follow the model directory's legal notice. |
| `Sponza.jpg` (development only) | Generated launcher derivative of the [Khronos glTF Sample Asset](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/edc7c9e67c639d230715049ee31f9a96a6babbbe/Models/Sponza) preview | Preserves the classic atrium composition, lion relief, and banner palette while removing letterboxing and rebuilding detail. Crytek Sponza contributors. Follow the model directory's legal notice. |
| `BistroExterior.jpg`, `BistroInteriorWine.jpg` | Sparkle Game D3D12 capture | [Amazon Lumberyard Bistro](https://developer.nvidia.com/orca), ORCA, CC BY 4.0. The Wine scene is the publisher's modified full interior. |
| `FerrisWheel.jpg` | Sparkle Game D3D12 capture | Ferris Wheel by Paweł Lisowski, CC0 1.0. |
| `BrutalistHall.jpg` | Sparkle Game D3D12 capture | [Brutalist Hall](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron-Media) by Advanced Micro Devices, MIT. |
| `SunTemple.jpg` | Sparkle Game D3D12 capture of the camera Domed Hall | [Unreal Engine Sun Temple](https://developer.nvidia.com/ue4-sun-temple) by Epic Games, ORCA, CC BY-NC-SA 4.0. Not for commercial use. |
| `AbandonedWarehouse.jpg` | Sparkle Game D3D12 capture | [Abandoned Warehouse](https://github.com/GPUOpen-LibrariesAndSDKs/Cauldron-Media) by denis_cliofas, with a tank by TooManyDemons, CC BY 4.0. |
| `Kitchen.jpg` | Sparkle Game D3D12 capture | [Kitchen](https://blendswap.com/blend/5156) by Jay-Artist, modified by Kate Anderson, CC BY. |
| `LivingRoom.jpg` | Sparkle Game D3D12 capture | [Living Room](https://casual-effects.com/data/) by Jay-Artist, CC BY 3.0. |
| `ZeroDayMeasureSeven.jpg` | Sparkle Game D3D12 capture | [Zero-Day](https://developer.nvidia.com/orca/beeple-zero-day) by Mike Winkelmann, ORCA, CC BY 4.0. |
| `StainedGlassLamp.jpg` | Sparkle Game D3D12 capture | [Stained Glass Lamp](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/StainedGlassLamp) by Eric Chadwick, Wayfair, CC BY 4.0. |
| `DiffuseTransmissionPlant.jpg` | Sparkle Game D3D12 capture | [Diffuse Transmission Plant](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/6927e3f720516e33929f0361d564a2c075f4b3d2/Models/DiffuseTransmissionPlant) by Eric Chadwick, Darmstadt Graphics Group, and Rico Cilliers, CC BY 4.0. |
