// Encodes the runtime shader map and code library, merging new compiles with entries kept from the accepted set.

#include "Cooking/Artifacts/ReplaceShaderArtifacts.h"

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

struct ArtifactTables final
{
	std::vector<std::uint8_t> Strings;
	std::vector<GlobalShaderMapEntry> Entries;
	std::vector<CookedShaderReflectionRecord> Reflection;
	std::vector<CookedShaderResourceBindingRecord> Bindings;
	std::map<ShaderCodeHash, ShaderBytecode> UniqueCode;

	ShaderMapStringRef AddString(std::string_view value)
	{
		const bool bValueEmpty = value.empty();
		if (bValueEmpty)
		{
			return {};
		}

		const auto offset = static_cast<std::uint32_t>(Strings.size());
		Strings.insert(Strings.end(), value.begin(), value.end());
		ShaderMapStringRef addString = {offset, static_cast<std::uint32_t>(value.size())};
		return addString;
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

	auto* const bytecodeData = result.Bytecode.data();
	const auto bytecodeSize = result.Bytecode.size();
	entry.CodeHash = Hash::Fnv1a64(bytecodeData, bytecodeSize);
	entry.ParameterSignature = BuildShaderParameterSignature(job.Shader.Parameters);
	entry.CompileInputHash = result.InputHash;
	entry.BackendVersion = compilerVersion;

	entry.ShaderName = tables.AddString(registration.ShaderName);
	entry.EntryPoint = tables.AddString(registration.EntryPoint);
	entry.BackendName = tables.AddString(kShaderCompilerName);
	const auto shaderTargetName = GetShaderTargetName(job.Target);
	entry.CodegenTarget = tables.AddString(shaderTargetName);
	AppendEntry(tables, entry, {result.Bytecode.data(), result.Bytecode.size()});

	const auto bindingCount = result.Reflection.Bindings.size();
	tables.BeginReflection(bindingCount);
	for (const ShaderReflectionResourceBinding& binding : result.Reflection.Bindings)
	{
		tables.AddBinding(binding.Name, {.Kind = binding.Kind, .Dimension = binding.Dimension, .Set = binding.Set, .Slot = binding.Slot, .ArrayCount = binding.ArrayCount});
	}
}

static void AppendAcceptedEntry(ArtifactTables& tables, const GlobalShaderMap& map, const CookedShaderLibrary& library, GlobalShaderMapEntry entry)
{
	const auto shaderNameText = map.ResolveString(entry.ShaderName);
	entry.ShaderName = tables.AddString(shaderNameText);
	const auto entryPointText = map.ResolveString(entry.EntryPoint);
	entry.EntryPoint = tables.AddString(entryPointText);
	const auto backendNameText = map.ResolveString(entry.BackendName);
	entry.BackendName = tables.AddString(backendNameText);
	const auto codegenTargetText = map.ResolveString(entry.CodegenTarget);
	entry.CodegenTarget = tables.AddString(codegenTargetText);

	// GlobalShaderMap::Open admits every code reference against this library.
	const ShaderBytecode code = library.GetBytecode(*library.Find(entry.CodeHash));
	AppendEntry(tables, entry, code);

	const std::span<const CookedShaderResourceBindingRecord> bindings = map.GetResourceBindings(entry);
	const auto bindingCount = bindings.size();
	tables.BeginReflection(bindingCount);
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
	for (std::size_t index = 0; index < plan.Jobs.size(); ++index)
	{
		entries.emplace(std::pair{plan.Jobs[index].Shader.GetTypeId(), plan.Jobs[index].Target}, EntrySource{.JobIndex = index});
	}

	for (const GlobalShaderMapEntry& entry : map.GetEntries())
	{
		const bool bBinarySearch = static_cast<bool>(std::ranges::binary_search(plan.Catalog, entry.ShaderType, {}, &ShaderContract::GetTypeId));
		if (bBinarySearch)
		{
			entries.try_emplace(std::pair{entry.ShaderType, entry.Target}, EntrySource{.Accepted = &entry});
		}
	}

	ArtifactTables tables;
	for (const auto& [key, source] : entries)
	{
		const bool bHasAccepted = static_cast<bool>(source.Accepted);
		if (bHasAccepted)
		{
			AppendAcceptedEntry(tables, map, library, *source.Accepted);
		}
		else
		{
			AppendCompiledEntry(tables, plan.Jobs[source.JobIndex], results[source.JobIndex], plan.Toolchain.Version);
		}
	}

	return tables;
}

static void WriteTables(const std::filesystem::path& mapPath, const std::filesystem::path& libraryPath, const ArtifactTables& tables)
{
	std::vector<CookedShaderCodeRecord> codeRecords;
	const auto uniqueCodeSize = tables.UniqueCode.size();
	codeRecords.reserve(uniqueCodeSize);
	CookedShaderLibraryHeader libraryHeader{.RecordCount = static_cast<std::uint32_t>(tables.UniqueCode.size())};
	for (const auto& [hash, code] : tables.UniqueCode)
	{
		const std::uint32_t offset = libraryHeader.CodeBlobSizeInBytes;
		const bool bCodeSizeAboveLimit = code.Size > (std::numeric_limits<std::uint32_t>::max)() - offset;
		if (bCodeSizeAboveLimit)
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
		auto* const bytesData = bytes.data();
		const auto byteCount = bytes.size();
		hash = Hash::ContinueFnv1a64(hash, bytesData, byteCount);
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

	libraryHeader.CookHash = Hash::FinalizeFnv1a64(hash);

	const GlobalShaderMapHeader mapHeader{
		.EntryCount = static_cast<std::uint32_t>(tables.Entries.size()),
		.CookHash = libraryHeader.CookHash,
		.ReflectionRecordCount = static_cast<std::uint32_t>(tables.Reflection.size()),
		.ResourceBindingRecordCount = static_cast<std::uint32_t>(tables.Bindings.size()),
		.StringTableSizeInBytes = static_cast<std::uint32_t>(tables.Strings.size())};

	Files::BinaryFileWriter map(mapPath);
	map.WriteValue(mapHeader);
	map.WriteArray(tables.Entries);
	map.WriteArray(tables.Reflection);
	map.WriteArray(tables.Bindings);
	map.WriteArray(tables.Strings);
	map.Close();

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

void WriteShaderArtifacts(
	const ShaderCookPlan& plan,
	std::span<const ShaderCompileResult> results,
	bool bRetainAcceptedEntries,
	const SparkleTools::StagedFile& map,
	const SparkleTools::StagedFile& library)
{
	// Retained code is borrowed from this library through both map and library encoding.
	CookedShaderLibrary existingLibrary;
	GlobalShaderMap existingMap;
	if (bRetainAcceptedEntries)
	{
		existingLibrary = CookedShaderLibrary::Open(library.FinalPath);
		existingMap = GlobalShaderMap::Open(map.FinalPath, existingLibrary);
	}

	const ArtifactTables tables = BuildTables(plan, results, existingMap, existingLibrary);
	WriteTables(map.StagedPath, library.StagedPath, tables);
}
