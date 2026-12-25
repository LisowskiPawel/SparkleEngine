// Encodes the runtime shader map and code library, merging new compiles with entries kept from the accepted set.

#include "Cooking/Artifacts/ShaderArtifactWriter.h"

#include "Compiler/ShaderCompilerToolchain.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/BinaryFileWriter.h"
#include "Core/Public/Hash/FnvHash.h"
#include "RHI/Public/Shaders/GlobalShaderMap.h"

#include <algorithm>
#include <filesystem>
#include <cstring>
#include <limits>
#include <map>
#include <span>
#include <string_view>
#include <vector>
#include <utility>

namespace ShaderArtifactWriter
{
	struct ArtifactTables final
	{
		std::vector<std::uint8_t> Strings;
		std::vector<GlobalShaderMapEntry> Entries;
		std::vector<CookedShaderReflectionRecord> Reflection;
		std::vector<CookedShaderResourceBindingRecord> Bindings;
		std::map<ShaderCodeHash, ShaderBytecode> UniqueCode;

		ShaderMapStringRef AddString(std::string_view value)
		{
			if (value.empty())
			{
				return {};
			}
			const auto offset = static_cast<std::uint32_t>(Strings.size());
			Strings.insert(Strings.end(), value.begin(), value.end());
			return {offset, static_cast<std::uint32_t>(value.size())};
		}

		void AddBinding(std::string_view name, CookedShaderResourceBindingRecord binding)
		{
			const ShaderMapStringRef reference = AddString(name);
			binding.NameOffsetInBytes = reference.OffsetInBytes;
			binding.NameSizeInBytes = reference.SizeInBytes;
			Bindings.push_back(binding);
		}

		void BeginReflection(std::size_t bindingCount)
		{
			Reflection.push_back({.ResourceBindingOffset = static_cast<std::uint32_t>(Bindings.size()), .ResourceBindingCount = static_cast<std::uint32_t>(bindingCount)});
		}
	};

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

	static void AppendCompiledEntry(ArtifactTables& tables, const ShaderCompileJob& job, const ShaderCompileResult& result, std::uint64_t compilerVersion)
	{
		const ShaderRegistrationDesc& registration = job.Shader.Registration;
		const RayTracingShaderMetadata& rayTracing = registration.RayTracing;
		GlobalShaderMapEntry entry{};
		entry.ShaderType = registration.TypeId;
		entry.Target = job.Target;
		entry.Stage = registration.Stage;
		entry.BinaryFormat = GetShaderBinaryFormat(job.Target);
		entry.Features = registration.Features;
		entry.RayPayloadSizeInBytes = rayTracing.PayloadSizeInBytes;
		entry.RayAttributeSizeInBytes = rayTracing.AttributeSizeInBytes;
		entry.MinimumRayRecursionDepth = rayTracing.MinimumRecursionDepth;
		entry.CodeHash = Hash::Fnv1a64(result.Bytecode.data(), result.Bytecode.size());
		entry.ParameterSignature = BuildShaderParameterSignature(job.Shader.parameterLayout);
		entry.CompileInputHash = result.InputHash;
		entry.BackendVersion = compilerVersion;
		entry.ShaderName = tables.AddString(registration.ShaderName);
		entry.EntryPoint = tables.AddString(registration.EntryPoint);
		entry.BackendName = tables.AddString(kShaderCompilerName);
		entry.CodegenTarget = tables.AddString(GetShaderTargetName(job.Target));
		AppendEntry(tables, entry, {result.Bytecode.data(), result.Bytecode.size()});
		tables.BeginReflection(result.Reflection.Bindings.size());
		for (const ShaderReflectionResourceBinding& binding : result.Reflection.Bindings)
		{
			tables.AddBinding(binding.Name, {.Kind = binding.Kind, .Dimension = binding.Dimension, .Set = binding.Set, .Slot = binding.Slot, .ArrayCount = binding.ArrayCount});
		}
	}

	static void AppendAcceptedEntry(ArtifactTables& tables, const GlobalShaderMap& map, const CookedShaderLibrary& library, GlobalShaderMapEntry entry)
	{
		entry.ShaderName = tables.AddString(map.ResolveString(entry.ShaderName));
		entry.EntryPoint = tables.AddString(map.ResolveString(entry.EntryPoint));
		entry.BackendName = tables.AddString(map.ResolveString(entry.BackendName));
		entry.CodegenTarget = tables.AddString(map.ResolveString(entry.CodegenTarget));
		// GlobalShaderMap::Open admits every code reference against this library.
		const ShaderBytecode code = library.GetBytecode(*library.Find(entry.CodeHash));
		AppendEntry(tables, entry, code);
		const std::span<const CookedShaderResourceBindingRecord> bindings = map.GetResourceBindings(entry);
		tables.BeginReflection(bindings.size());
		for (const CookedShaderResourceBindingRecord& binding : bindings)
		{
			const std::string_view name = map.ResolveString({binding.NameOffsetInBytes, binding.NameSizeInBytes});
			tables.AddBinding(name, binding);
		}
	}

	struct EntrySource final
	{
		const GlobalShaderMapEntry* Accepted = nullptr;
		std::size_t JobIndex = 0;
	};

	static ArtifactTables BuildTables(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, const GlobalShaderMap& map, const CookedShaderLibrary& library)
	{
		std::map<std::pair<ShaderTypeId, ShaderTarget>, EntrySource> entries;
		for (std::size_t index = 0; index < plan.jobs.size(); ++index)
		{
			entries.emplace(std::pair{plan.jobs[index].Shader.GetTypeId(), plan.jobs[index].Target}, EntrySource{.JobIndex = index});
		}
		for (const GlobalShaderMapEntry& entry : map.GetEntries())
		{
			if (std::ranges::binary_search(plan.catalog, entry.ShaderType, {}, &ShaderContract::GetTypeId))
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
				AppendCompiledEntry(tables, plan.jobs[source.JobIndex], results[source.JobIndex], plan.toolchain.Version);
			}
		}
		return tables;
	}

	static void WriteTables(const std::filesystem::path& mapPath, const std::filesystem::path& libraryPath, const ArtifactTables& tables)
	{
		std::vector<CookedShaderCodeRecord> codeRecords;
		codeRecords.reserve(tables.UniqueCode.size());
		CookedShaderLibraryHeader libraryHeader{.RecordCount = static_cast<std::uint32_t>(tables.UniqueCode.size())};
		for (const auto& [hash, code] : tables.UniqueCode)
		{
			const std::uint32_t offset = libraryHeader.CodeBlobSizeInBytes;
			if (code.Size > (std::numeric_limits<std::uint32_t>::max)() - offset)
			{
				throw Diagnostics::Error("Cooked shader library exceeds its byte limit.");
			}
			const auto size = static_cast<std::uint32_t>(code.Size);
			codeRecords.push_back({.CodeHash = hash, .Code = {offset, size}});
			libraryHeader.CodeBlobSizeInBytes += size;
		}

		// The hash covers the map arrays in file order, then the code records and the code they address.
		std::uint64_t hash = Hash::kFnv64OffsetBasis;
		const auto appendArray = [&hash](const auto& array)
		{
			const std::span<const std::byte> bytes = std::as_bytes(std::span(array));
			hash = Hash::ContinueFnv1a64(hash, bytes.data(), bytes.size());
		};
		appendArray(tables.Entries);
		appendArray(tables.Reflection);
		appendArray(tables.Bindings);
		appendArray(tables.Strings);
		appendArray(codeRecords);
		for (const auto& entry : tables.UniqueCode)
		{
			const ShaderBytecode& code = entry.second;
			hash = Hash::ContinueFnv1a64(hash, code.Data, code.Size);
		}
		libraryHeader.PublicationHash = Hash::FinalizeFnv1a64(hash);

		const GlobalShaderMapHeader mapHeader{
			.EntryCount = static_cast<std::uint32_t>(tables.Entries.size()),
			.PublicationHash = libraryHeader.PublicationHash,
			.ReflectionRecordCount = static_cast<std::uint32_t>(tables.Reflection.size()),
			.ResourceBindingRecordCount = static_cast<std::uint32_t>(tables.Bindings.size()),
			.StringTableSizeInBytes = static_cast<std::uint32_t>(tables.Strings.size())
		};
		Files::WriteBinaryFile(mapPath, mapHeader, tables.Entries, tables.Reflection, tables.Bindings, tables.Strings);

		Files::BinaryFileWriter library(libraryPath);
		library.WriteValue(libraryHeader);
		library.WriteArray(codeRecords);
		for (const auto& entry : tables.UniqueCode)
		{
			const ShaderBytecode& code = entry.second;
			library.WriteBytes(code.Data, code.Size);
		}
		library.Close();
	}
}

void WriteShaderArtifacts(const ShaderCookPlan& plan, std::span<const ShaderCompileResult> results, bool bRetainAcceptedEntries, const Files::StagedFile& map, const Files::StagedFile& library)
{
	// Retained code is borrowed from this library through both map and library encoding.
	CookedShaderLibrary existingLibrary;
	GlobalShaderMap existingMap;
	if (bRetainAcceptedEntries)
	{
		existingLibrary = CookedShaderLibrary::Open(library.FinalPath);
		existingMap = GlobalShaderMap::Open(map.FinalPath, existingLibrary);
	}

	const ShaderArtifactWriter::ArtifactTables tables = ShaderArtifactWriter::BuildTables(plan, results, existingMap, existingLibrary);
	ShaderArtifactWriter::WriteTables(map.StagedPath, library.StagedPath, tables);
}
