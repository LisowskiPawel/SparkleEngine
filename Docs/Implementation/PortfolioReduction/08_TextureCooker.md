# TextureCooker

[Execution order and shared delivery rules](README.md) | [Closed scope record](../PortfolioScopeDecisions.md) | [Engineering](../../Engineering.md)

Delivery complete. [Cleanup verification](../../../build/validation/portfolio-reduction/texturecooker-cleanup/REPORT.md)

**Execution order 08 of 21.** [Stage queue](README.md#suggested-execution-order)

## Outcome and ownership

TextureCooker owns the standalone parallel texture pipeline and its quality policies.

The pipeline supports standalone request-file cooking, BC-compressed GPU products and DDS mip preservation. It admits PNG, TGA, JPEG, HDR and EXR. RGBA32F is the default for HDR, with BC6H available by explicit request. The request carries the texture dimension, channel selection and color policy.

Dominant execution owner for TX-01, TX-02, TX-04, TX-05, TX-06, TX-07 and TX-08.

## Retained controls

Use the [native Bistro and Knight request inventory](../../../build/validation/portfolio-texturecooker-stage0-20261128/report.md), [decoder admission checks](../../../build/validation/portfolio-reduction/texturecooker-stage-1/REPORT.md) and [processing and publication checks](../../../build/validation/portfolio-reduction/texturecooker-stage-2/REPORT.md). Freeze the source bytes, normalized request rows and selected tool and dependency identities for the controls affected by a change.

| Route | Control and expected behavior |
| --- | --- |
| PNG and TGA through stb | Actual engine default and Knight Base/Curtains PNG requests. Include 8- and 16-bit PNG and a manual TGA request to exercise the two retained stb admissions. Check color, channels, alpha and mip selection. |
| JPEG through WIC | Actual CesiumMan material request plus both `.jpg` and `.jpeg` suffixes. Keep worker COM, JPEG signature admission and metadata/decode agreement. |
| DDS through DirectXTex | Use actual external Bistro DDS requests with `preserve-existing`. Check mip inventory and exact block bytes where preservation applies. Keep separate generate and no-mips controls. |
| HDR and EXR | Use a manual Radiance input and the actual automatic engine sky EXR request. Automatic material and engine-default requests use `rgba32f`. Compare explicit `bc6h` and `rgba32f` on identical opaque HDR pixels. A manual BC6H request selects `BC6H_UF16` where the format is applicable. Alpha that requires storage selects float. |
| Negative HDR and BC6H quality | With an opaque, constant negative RGB EXR, the unsigned BC6H block matches the zero control. Compare mixed signed RGB against the existing per-mip quality limits using `max(RGB, 0)` as the reference. RGBA32F preserves the finite negative values. A negative value alone does not reject the request. Non-finite HDR and BC6H overflow reject before publication. Quality failure reports the explicit RGBA32F choice. |

## Request and publication flow

AssetCooker and MaterialCooker use the shared request policy and codec. The command resolves each source once for publication path validation and worker reads. The loader selects the decoder from the requested suffix and admits metadata before allocating decoded images. The processor applies channel and color policy, handles normals, keeps or generates mips and selects the output encoding through DirectXTex. [Integration precedents](../../References.md#integration-precedents)

The batch runs bounded worker jobs that write complete staged `.stex` files, emit supervised progress and settle before reporting source failures. Core holds the destination locks through staging and publication. A failed batch discards staged files while the locks are held. Launcher consumes the shared progress stream, and the Renderer reads accepted `.stex` files.
