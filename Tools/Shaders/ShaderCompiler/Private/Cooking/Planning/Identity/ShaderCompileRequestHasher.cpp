#include "Cooking/Planning/Identity/ShaderCompileRequestHasher.h"

#include "Compiler/ShaderCompileProfile.h"
#include "Core/Public/Hash/HashUtils.h"

std::uint64_t HashShaderCompileRequest(const ShaderCompileRequest& request)
{
	std::string canonical;
	canonical.reserve(256);

	const auto appendString = [&canonical](std::string_view value)
	{
		canonical += std::to_string(value.size());
		canonical += ':';
		canonical += value;
		canonical += ';';
	};

	appendString("Sparkle.ShaderCompileRequest");
	appendString(request.VirtualSourcePath);
	appendString(BuildShaderTargetProfile(request));
	appendString(request.Shader.Registration.EntryPoint);
	if (IsSpirVTarget(request.Target))
	{
		appendString("StorageImageFormatUnknown");
		canonical += bSpirVUseUnknownStorageImageFormat ? '1' : '0';
		appendString("DirectXBufferLayout");
		canonical += bSpirVUseDirectXBufferLayout ? '1' : '0';
		appendString("DescriptorBindings=Canonical");
	}
	canonical += std::to_string(static_cast<std::uint32_t>(request.Shader.Registration.Stage));
	canonical += '|';
	canonical += std::to_string(static_cast<std::uint32_t>(request.Target));
	canonical += '|';
	// Keep the unit and feature encoding used by existing cooked products and debug receipts.
	const bool bLibrary = IsRayTracingShaderStage(request.Shader.Registration.Stage);
	constexpr std::uint32_t libraryFeatureBit = 1u << 3u;
	const auto featureBits = static_cast<std::uint32_t>(request.CompilerFeatures) | (bLibrary ? libraryFeatureBit : 0u);
	canonical += bLibrary ? '1' : '0';
	canonical += '|';
	canonical += std::to_string(featureBits);
	canonical += '|';
	canonical += request.Settings.bEnableDebugInfo ? '1' : '0';
	canonical += request.Settings.bEnableOptimizations ? '1' : '0';
	canonical += request.Settings.bTreatWarningsAsErrors ? '1' : '0';
	canonical += request.Settings.bStripDebugInfo ? '1' : '0';
	for (const ShaderDescriptorBindingRemap& remap : request.DescriptorBindingRemaps)
	{
		appendString(remap.Name);
		canonical += ':';
		canonical += std::to_string(remap.Set);
		canonical += ':';
		canonical += std::to_string(remap.Binding);
		canonical += ';';
	}

	if (request.Shader.parameterStruct)
	{
		appendString(request.Shader.parameterStruct->AutoParametersName);
		for (const auto& value : request.Shader.parameterStruct->Values)
		{
			appendString(value.Name);
			appendString(value.HlslType);
			canonical += std::to_string(value.OffsetInBytes) + ":" + std::to_string(value.SizeInBytes) + ";";
		}
	}

	const std::uint64_t hash = Hash::Fnv1a64(canonical);
	return hash != 0 ? hash : Hash::kFnv64OffsetBasis;
}
