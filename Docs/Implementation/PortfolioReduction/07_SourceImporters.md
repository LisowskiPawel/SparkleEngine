# SourceImporters implementation

[Execution order](README.md) | [Scope decisions](../PortfolioScopeDecisions.md#sourceimporters)

## Stage 2: Narrow qualified clip and curve inputs

**Conditional code acceptance (IM-08/IM-09).** CesiumMan's required clip passed import and cook. CPU playback of the cooked archive exceeded the frozen translation, rotation and skinned-position bounds. Qualify CesiumMan within those bounds and verify playback on D3D12 and Vulkan. [CesiumMan recheck](../../../build/validation/portfolio-reduction/sourceimporters-stage-2/REPORT.md#production-archive-recheck)

Keep current clip and curve support until CesiumMan qualifies. Then admit explicit selected clips in the existing translators and remove only unused curve and all-clip branches. Preserve TRS and quaternion interpolation, timing, joint bindings, external FBX textures, safe admission and bounded preparation. Verify supported and rejected inputs through the real importer and SceneCooker. [SceneCooker scope](../PortfolioScopeDecisions.md#scenecooker-additional-decision)
