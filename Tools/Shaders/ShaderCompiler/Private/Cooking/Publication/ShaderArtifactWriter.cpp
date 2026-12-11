#include "PCH.h"

#include "Cooking/Publication/ShaderArtifactWriter.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Cooking/Compilation/ShaderCompileBatch.h"
#include "Cooking/Publication/ReflectionSerializer.h"
#include "Cooking/Planning/ShaderCookPipelinePlan.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Core/Public/Hash/HashUtils.h"
#include "Core/Public/Strings/StringTableBuilder.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <cstring>
#include <format>
#include <map>
#include <span>
#include <string_view>
#include <tuple>
#include <vector>
#include <utility>

namespace ShaderArtifactWriter
{
	struct ArtifactTables final
	{
		Strings::StringTableBuilder Strings;
		std::vector<GlobalShaderMapEntry> Entries;
		std::vector<ShaderMapBindingRecord> Bindings;
		ShaderReflectionTables Reflection;
		std::map<ShaderCodeHash, ShaderBytecode> UniqueCode;
	};

	static ShaderMapStringRef AddString(ArtifactTables& tables, std::string_view value)
	{
		const auto entry = tables.Strings.Add(value);
		return {entry.OffsetInBytes, entry.SizeInBytes};
	}

	static ShaderStageMask ToStageMask(ShaderStageVisibility visibility) noexcept
	{
		switch (visibility)
		{
			case ShaderStageVisibility::Vertex:
				return ShaderStageMask::Vertex;
			case ShaderStageVisibility::Pixel:
				return ShaderStageMask::Pixel;
			case ShaderStageVisibility::Compute:
				return ShaderStageMask::Compute;
			case ShaderStageVisibility::RayTracing:
				return ShaderStageMask::AllRayTracing;
			case ShaderStageVisibility::AllGraphics:
				return ShaderStageMask::Vertex | ShaderStageMask::Pixel;
			case ShaderStageVisibility::All:
				return ShaderStageMask::Vertex | ShaderStageMask::Pixel | ShaderStageMask::Compute | ShaderStageMask::AllRayTracing;
			case ShaderStageVisibility::None:
			default:
				return ShaderStageMask::None;
		}
	}

	static std::uint32_t FindBindingIndex(std::span<const ShaderDescriptorBindingRemap> bindingRemaps, std::string_view name)
	{
		const auto found = std::ranges::find(bindingRemaps, name, &ShaderDescriptorBindingRemap::Name);
		if (found == bindingRemaps.end())
		{
			throw Diagnostics::Error(std::format("Compiled shader output is missing descriptor binding '{}'.", name));
		}

		return found->Binding;
	}

	static void AppendEntry(ArtifactTables& tables, GlobalShaderMapEntry entry, ShaderBytecode bytecode)
	{
		const auto [code, bInserted] = tables.UniqueCode.try_emplace(entry.CodeHash, bytecode);
		if (!bInserted)
		{
			const bool bSameCode = code->second.Size == bytecode.Size && std::memcmp(code->second.Data, bytecode.Data, bytecode.Size) == 0;
			if (!bSameCode)
			{
				throw Diagnostics::Error("Two shader code records collided on one code hash.");
			}
		}
		entry.ReflectionRecordIndex = static_cast<std::uint32_t>(tables.Entries.size());
		tables.Entries.push_back(entry);
	}

	static void AppendCompiledEntry(ArtifactTables& tables, const ShaderCookDesc& shader, const ShaderCompileJob& job, const ShaderCompileResult& result)
	{
		const ShaderCompileRequest& request = job.Request;
		if (request.VirtualSourcePath != shader.sourcePath)
		{
			throw Diagnostics::Error(std::format("Compiled shader product for '{}' does not match its catalog source.", shader.shaderTypeName));
		}
		GlobalShaderMapEntry entry{};
		entry.ShaderType = shader.shaderTypeId;
		entry.Target = request.Target;
		entry.Stage = shader.stage;
		entry.BinaryFormat = GetShaderBinaryFormat(request.Target);
		entry.Features = shader.features;
		entry.RayPayloadSizeInBytes = shader.rayTracing.PayloadSizeInBytes;
		entry.RayAttributeSizeInBytes = shader.rayTracing.AttributeSizeInBytes;
		entry.MinimumRayRecursionDepth = shader.rayTracing.MinimumRecursionDepth;
		entry.LocalRecordSizeInBytes = shader.rayTracing.LocalRecordSizeInBytes;
		entry.LocalRecordSignature = shader.rayTracing.LocalRecordSignature;
		entry.CodeHash = Hash::Fnv1a64(result.Bytecode.data(), result.Bytecode.size());
		entry.ParameterSignature = BuildShaderParameterSignature(shader.parameterLayout);
		entry.CompileInputHash = job.InputHash;
		entry.BackendVersion = job.BackendVersion;
		entry.ShaderName = AddString(tables, shader.shaderTypeName);
		entry.EntryPoint = AddString(tables, request.EntryPoint);
		entry.BackendName = AddString(tables, kShaderCompilerName);
		entry.CodegenTarget = AddString(tables, GetShaderTargetName(request.Target));
		const auto parameters = shader.parameterLayout.GetParameters();
		entry.BindingRecordOffset = static_cast<std::uint32_t>(tables.Bindings.size());
		entry.BindingRecordCount = static_cast<std::uint32_t>(parameters.size());
		for (const PassParameterDesc& parameter : parameters)
		{
			tables.Bindings.push_back(
			    ShaderMapBindingRecord{
			        .Name = AddString(tables, parameter.Name),
			        .SemanticKind = parameter.Kind,
			        .ResourceDomain = parameter.ResourceDomain,
			        .Access = parameter.Access,
			        .VisibilityMask = ToStageMask(parameter.Visibility),
			        .LogicalBindingIndex = FindBindingIndex(request.DescriptorBindingRemaps, parameter.Name),
			        .ArrayCount = parameter.ArrayCount,
			        .ValueSizeInBytes = parameter.ValueSizeInBytes});
		}
		AppendEntry(tables, entry, {result.Bytecode.data(), result.Bytecode.size()});
	}

	static void AppendAcceptedEntry(ArtifactTables& tables, const GlobalShaderMap& map, const CookedShaderLibrary& library, GlobalShaderMapEntry entry)
	{
		const auto bindings = map.GetBindings(entry);
		entry.ShaderName = AddString(tables, map.ResolveString(entry.ShaderName));
		entry.EntryPoint = AddString(tables, map.ResolveString(entry.EntryPoint));
		entry.BackendName = AddString(tables, map.ResolveString(entry.BackendName));
		entry.CodegenTarget = AddString(tables, map.ResolveString(entry.CodegenTarget));
		entry.BindingRecordOffset = static_cast<std::uint32_t>(tables.Bindings.size());
		for (ShaderMapBindingRecord binding : bindings)
		{
			binding.Name = AddString(tables, map.ResolveString(binding.Name));
			tables.Bindings.push_back(binding);
		}
		// GlobalShaderMap::Open admits every code reference against this library.
		const ShaderBytecode code = library.GetBytecode(*library.Find(entry.CodeHash));
		AppendEntry(tables, entry, code);
	}

	struct EntrySource final
	{
		const GlobalShaderMapEntry* Accepted = nullptr;
		std::size_t JobIndex = 0;
	};

	static ArtifactTables BuildTables(const ShaderCookPipelinePlan& plan, const ShaderCompileBatch& results, const GlobalShaderMap& map, const CookedShaderLibrary& library)
	{
		std::map<std::pair<ShaderTypeId, ShaderTarget>, EntrySource> entries;
		for (std::size_t index = 0; index < plan.jobs.size(); ++index)
		{
			const ShaderCompileRequest& request = plan.jobs[index].Request;
			const auto key = std::pair{request.ShaderType, request.Target};
			if (!entries.try_emplace(key, EntrySource{.JobIndex = index}).second)
			{
				throw Diagnostics::Error("Global shader map production contains a duplicate logical key.");
			}
		}
		for (const GlobalShaderMapEntry& entry : map.GetEntries())
		{
			if (std::ranges::binary_search(plan.registeredShaderTypes, entry.ShaderType))
			{
				entries.try_emplace(std::pair{entry.ShaderType, entry.Target}, EntrySource{.Accepted = &entry});
			}
		}

		ArtifactTables tables;
		for (const auto& [key, source] : entries)
		{
			if (source.Accepted)
			{
				AppendAcceptedEntry(tables, map, library, *source.Accepted);
			}
			else
			{
				const ShaderCompileJob& job = plan.jobs[source.JobIndex];
				AppendCompiledEntry(tables, plan.shaders.at(job.ShaderIndex), job, results.GetResultForJob(source.JobIndex));
			}
		}
		// Keep entry and binding strings ahead of reflection strings in the map.
		for (const auto& [key, source] : entries)
		{
			if (source.Accepted)
			{
				AppendShaderReflection(map, *source.Accepted, tables.Strings, tables.Reflection);
			}
			else
			{
				AppendShaderReflection(results.GetResultForJob(source.JobIndex).Reflection, tables.Strings, tables.Reflection);
			}
		}
		return tables;
	}

	static std::vector<CookedShaderCodeRecord> BuildCodeRecords(const std::map<ShaderCodeHash, ShaderBytecode>& uniqueCode, std::vector<std::uint8_t>& codeBlob)
	{
		std::vector<CookedShaderCodeRecord> codeRecords;
		for (const auto& [hash, code] : uniqueCode)
		{
			const std::uint32_t offset = static_cast<std::uint32_t>(codeBlob.size());
			const auto* bytes = static_cast<const std::uint8_t*>(code.Data);
			codeBlob.insert(codeBlob.end(), bytes, bytes + code.Size);
			codeRecords.push_back(CookedShaderCodeRecord{.CodeHash = hash, .Code = ShaderCodeBlobRef{offset, static_cast<std::uint32_t>(code.Size)}});
		}
		return codeRecords;
	}

	static void WriteArtifacts(
	    const std::filesystem::path& mapPath,
	    const std::filesystem::path& libraryPath,
	    const ArtifactTables& tables,
	    const std::vector<CookedShaderCodeRecord>& codeRecords,
	    const std::vector<std::uint8_t>& codeBlob)
	{
		const auto& reflection = tables.Reflection;
		const auto mapArrays = std::tie(
		    tables.Entries,
		    tables.Bindings,
		    reflection.reflectionRecords,
		    reflection.resourceBindings,
		    reflection.constantBuffers,
		    reflection.constantBufferMembers,
		    reflection.inputElements,
		    reflection.pushConstantRanges,
		    reflection.specializationConstants,
		    tables.Strings.GetBytes());
		std::uint64_t hash = Hash::kFnv64OffsetBasis;
		std::apply([&](const auto&... arrays) { ((hash = Hash::ContinueFnv1a64Vector(hash, arrays)), ...); }, mapArrays);
		hash = Hash::ContinueFnv1a64Vector(hash, codeRecords);
		hash = Hash::ContinueFnv1a64Vector(hash, codeBlob);
		const auto publicationHash = Hash::FinalizeFnv1a64(hash);

		GlobalShaderMapHeader mapHeader{};
		mapHeader.EntryCount = static_cast<std::uint32_t>(tables.Entries.size());
		mapHeader.PublicationHash = publicationHash;
		mapHeader.BindingRecordCount = static_cast<std::uint32_t>(tables.Bindings.size());
		mapHeader.ReflectionRecordCount = static_cast<std::uint32_t>(reflection.reflectionRecords.size());
		mapHeader.ResourceBindingRecordCount = static_cast<std::uint32_t>(reflection.resourceBindings.size());
		mapHeader.ConstantBufferRecordCount = static_cast<std::uint32_t>(reflection.constantBuffers.size());
		mapHeader.ConstantBufferMemberRecordCount = static_cast<std::uint32_t>(reflection.constantBufferMembers.size());
		mapHeader.InputElementRecordCount = static_cast<std::uint32_t>(reflection.inputElements.size());
		mapHeader.PushConstantRangeRecordCount = static_cast<std::uint32_t>(reflection.pushConstantRanges.size());
		mapHeader.SpecializationConstantRecordCount = static_cast<std::uint32_t>(reflection.specializationConstants.size());
		mapHeader.StringTableSizeInBytes = tables.Strings.SizeInBytes();
		std::apply([&](const auto&... arrays) { Files::WriteBinaryFile(mapPath, mapHeader, arrays...); }, mapArrays);

		CookedShaderLibraryHeader libraryHeader{};
		libraryHeader.RecordCount = static_cast<std::uint32_t>(codeRecords.size());
		libraryHeader.PublicationHash = publicationHash;
		libraryHeader.CodeBlobSizeInBytes = static_cast<std::uint32_t>(codeBlob.size());
		Files::WriteBinaryFile(libraryPath, libraryHeader, codeRecords, codeBlob);
	}

	void Write(
	    const ShaderCookPipelinePlan& plan,
	    const ShaderCompileBatch& compileResults,
	    bool bReplaceCompleteCatalog,
	    const std::filesystem::path& mapPath,
	    const std::filesystem::path& libraryPath,
	    const std::filesystem::path& stagedMapPath,
	    const std::filesystem::path& stagedLibraryPath)
	{
		// Retained code is borrowed from this library through both map and library encoding.
		CookedShaderLibrary existingLibrary;
		GlobalShaderMap existingMap;
		if (!bReplaceCompleteCatalog)
		{
			existingLibrary = CookedShaderLibrary::Open(libraryPath);
			existingMap = GlobalShaderMap::Open(mapPath, existingLibrary);
		}

		const ArtifactTables tables = BuildTables(plan, compileResults, existingMap, existingLibrary);
		std::vector<std::uint8_t> codeBlob;
		const auto codeRecords = BuildCodeRecords(tables.UniqueCode, codeBlob);
		WriteArtifacts(stagedMapPath, stagedLibraryPath, tables, codeRecords, codeBlob);
	}
}
