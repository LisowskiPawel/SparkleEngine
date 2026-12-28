# Time of day

`TimeOfDay` lights a level for any hour of a 24-hour day. It sets two things in the running world: the sky and the first
directional light, which it creates if the level has none. The renderer does not know that time of day exists.

## Responsibilities

| Part | Responsibility |
| --- | --- |
| `world.TimeOfDay` | The only place that holds the hour. The editor's slider and the game's T key change it. |
| `TimeOfDay` | Chooses the two photographs around the hour and submits the sky and the light as ordinary world edits. |
| `Daylight` | Computes where the sun and the moon stand and how bright they and the sky are. It knows no engine types. |
| `SceneSkyDesc` | Describes a sky as two images whose light adds up. Levels store the first one only. |
| `RenderScene` | Draws a new sky once its textures are resident, and the previous one until then. The photograph after the next one loads ahead, so a passing day does not wait. Until the first sky of a level is resident, the sky is black. |

A level whose sky shows a texture of its own, such as the Cornell box, keeps its light, and so does a
level whose sky is switched off. Light edited by hand stays until the hour or the level changes. Undo brings back the light of
the edit, whatever the hour is now. Time of day never writes level files, but saving a level in the editor writes the sun and
the first photograph as they are at that hour, and loading the level lights it anew. Only the first directional light follows
the hour.

## Light

- **Place and date:** the sun over Paris, 48.86 N, on 18 September, in solar time. Day and night are about equally long, and
  noon has the sun at 42.7 degrees. North is an authored value, 114.5 degrees from +X toward +Z. With it the
  evening sun stands where the cameras of the levels were composed for.
- **Sun, moon and clear sky:** [Janiczek and DeYoung 1987, USNO Circular 171](https://apps.dtic.mil/sti/trecms/pdf/AD1112511.pdf),
  which covers day, twilight and night with one set of formulas.
- **Partly cloudy sky:** `0.3 + 45 sin(elevation)` klx, the
  [IES daylight model](https://www.researchgate.net/publication/233448002_Solar_Illumination_and_Estimating_Daylight_Availability_of_Global_Solar_Irradiance).
  The brighter of the two sky models is used. They cross near sunrise and sunset, so the change is not visible.
- **Color of the sun and the moon:** the optical depths of
  [Hillaire 2020](https://github.com/sebh/UnrealEngineSkyAtmosphere/blob/master/Application/SkyAtmosphereCommon.cpp) over the
  air mass of Circular 171.

One directional light is the sun or the moon, whichever is brighter. They change places near 2.3 degrees below the horizon,
where both give about 0.008 lux and the sky gives about 130.

## Sky

Seventeen photographs cover the day, and neighbours show different kinds of cloud. Each belongs to the hour at which the sun
over Paris stands as high as in the photograph, or the full moon at night. Between two hours the sky fades from one photograph
to the next, as [`SetCubemapBlend`](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/SkyLight/SetCubemapBlend)
does in Unreal Engine. Both are turned about the up axis so that their sun follows the computed one, like the environment rotation of
[vk_gltf_renderer](https://github.com/nvpro-samples/vk_gltf_renderer/blob/master/docs/user-guide.md). The motion
vectors of the sky include this turn, so that the denoiser and the upscaler can follow the clouds.

A photograph supplies the pattern and the color of the sky, not its brightness: dividing by the illuminance it gives level
ground makes every photograph send the light the model asks for. The cooker takes the sun's disc out (`linear-without-sun`),
because the directional light already is the sun.

| Hour | Photograph | Height of its light | Illuminance of value one |
| --- | --- | --- | --- |
| 0.00 | `NightSkyHDRI003` | moon 45.1 | 0.136 |
| 4.10 | `kloppenheim_02_puresky` | moon 17.0 | 0.527 |
| 5.27 | `EveningSkyHDRI039B` | set to -6 | 0.904 |
| 5.63 | `MorningSkyHDRI011B` | set to -2.5 | 0.965 |
| 5.99 | `EveningSkyHDRI037B` | sun 1.1 | 1.304 |
| 7.68 | `DaySkyHDRI012B` | sun 17.5 | 0.346 |
| 9.58 | `DaySkyHDRI028B` | sun 33.4 | 1.324 |
| 10.77 | `DaySkyHDRI057B` | sun 40.1 | 1.065 |
| 12.00 | `DaySkyHDRI055B` | sun 41.2 | 0.365 |
| 13.44 | `DaySkyHDRI006B` | sun 39.2 | 0.969 |
| 14.64 | `DaySkyHDRI070B` | sun 31.9 | 1.042 |
| 16.00 | `DaySkyHDRI048B` | sun 20.4 | 0.943 |
| 17.12 | `EveningSkyHDRI048B` | glow 9.8 | 0.647 |
| 17.81 | `EveningSkyHDRI005B` | glow 3.0 | 0.330 |
| 18.42 | `EveningSkyHDRI007B` | set to -3 | 0.641 |
| 18.73 | `EveningSkyHDRI017B` | set to -6 | 0.821 |
| 19.55 | `qwantani_moonrise_puresky` | moon 13.8 | 1.209 |

Heights are the elevation in degrees of the brightest texel. Illuminance is the cosine-weighted integral of the upper
hemisphere of the 4K image, with texels limited to 30 as the cooker does. With a limit of 15 or 60 the light of the
ambientCG day skies changes by at most 3 percent; that of `NightSkyHDRI003`, whose moon has a bright glow, by -4 or +7
percent. The four twilight photographs show no sun, so their hours were set by eye from the color of the sky. At 17.12
and 17.81 clouds hide the sun, and the height is that of the glow.

## How well it fits

The photographs that show the sun keep its real brightness, so their own ratio of direct sunlight to skylight can be compared
with the model:

| Photograph | Sun height | Ratio in the photograph | Ratio in the model |
| --- | --- | --- | --- |
| `EveningSkyHDRI037B` | 1.1 | 1.1 | 0.4 |
| `DaySkyHDRI012B` | 17.4 | 6.3 | 4.8 |
| `DaySkyHDRI048B` | 20.4 | 3.0 | 4.6 |
| `DaySkyHDRI070B` | 31.9 | 2.8 | 3.7 |
| `DaySkyHDRI028B` | 33.4 | 2.6 | 3.6 |
| `DaySkyHDRI006B` | 39.2 | 2.3 | 3.3 |
| `DaySkyHDRI057B` | 40.1 | 3.0 | 3.3 |
| `DaySkyHDRI055B` | 41.2 | 6.6 | 3.3 |

`DaySkyHDRI062B` was left out for this reason: its clouds dim the sun to a ratio of 0.7 where the model has 5.1.

## Simplifications

- The photographs were taken on different days and in other places. Clouds fade into one another; they do not drift.
- The sun is never behind a cloud: direct sunlight is that of a clear sky at every hour.
- The moon is always full and stands exactly opposite the sun.
- Between two photographs whose sun stands at different heights, the glow around the sun appears at both.
- When the hour moves slowly, DLSS Ray Reconstruction keeps part of the light that is gone. After 43 minutes of dusk in 520
  frames, the picture is 19.4 of 255 steps from the settled one, and it needs several hundred frames to settle. The noisy
  light it receives is right: it agrees with that of a fresh start to 0.03%. Resetting the history settles it in 16 frames.
