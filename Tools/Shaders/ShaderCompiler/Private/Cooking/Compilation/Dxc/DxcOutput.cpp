#include "PCH.h"

#include "Cooking/Compilation/Dxc/DxcOutput.h"
#include "Cooking/Compilation/Dxc/DxcProducer.h"
#include "Compiler/Dxil/DxilDebugArtifacts.h"
#include "Compiler/Dxil/DxilReflectionExtractor.h"
#include "Compiler/ShaderCompileProfile.h"
#include "Compiler/SpirV/SpirVDisassembler.h"
#include "Compiler/SpirV/SpirVReflectionExtractor.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <Windows.h>
#include <ObjIdl.h> // IWYU pragma: keep
#include <dxcapi.h>
#include <wrl/client.h>
#include <algorithm>
#include <iterator>
#include <span>
#include <string>
#include <utility>

static constexpr std::size_t kMaximumCompilerArtifactBytes = 64u * 1024u * 1024u;

static void RejectReparsePoint(const std::filesystem::path& path)
{
	const DWORD attributes = GetFileAttributesW(path.c_str());
	const bool bMissing = attributes == INVALID_FILE_ATTRIBUTES;
	const bool bReparse = (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
	if (bMissing || bReparse)
	{
		throw Diagnostics::Error("DXC output is missing or traverses a reparse point.");
	}
}

static std::vector<std::uint8_t> ReadCompilerBytes(const std::filesystem::path& path)
{
	RejectReparsePoint(path);
	std::vector<std::uint8_t> bytes;
	std::string error;
	if (!Files::TryReadAllBytes(path, bytes, error, kMaximumCompilerArtifactBytes))
	{
		throw Diagnostics::Error(error);
	}
	if (bytes.empty())
	{
		throw Diagnostics::Error("DXC emitted an empty required artifact.");
	}
	return bytes;
}

static void ValidateSpirVTarget(std::uint32_t expectedVersion, std::span<const std::uint8_t> code)
{
	std::uint32_t header[2]{};
	if (code.size() < sizeof(header))
	{
		throw Diagnostics::Error("DXC emitted a truncated SPIR-V header.");
	}
	std::memcpy(header, code.data(), sizeof(header));
	if (header[0] != 0x07230203u || header[1] != expectedVersion)
	{
		throw Diagnostics::Error("DXC emitted the wrong SPIR-V target version.");
	}
}

static void ValidateDxilTarget(IDxcUtils& utils, const ShaderCompileRequest& request, std::span<const std::uint8_t> code)
{
	const auto expectedVersion = GetShaderNativeTarget(request.Target).ModuleVersion;
	const DxcBuffer buffer{.Ptr = code.data(), .Size = code.size(), .Encoding = 0};
	void* program = nullptr;
	UINT32 size = 0;
	const HRESULT status = utils.GetDxilContainerPart(&buffer, DXC_PART_DXIL, &program, &size);
	const bool bPartAvailable = SUCCEEDED(status) && program;
	if (!bPartAvailable || size < sizeof(std::uint32_t))
	{
		throw Diagnostics::Error("DXC emitted invalid DXIL code.");
	}
	std::uint32_t version = 0;
	std::memcpy(&version, program, sizeof(version));
	constexpr std::uint32_t stageKinds[] = {1, 0, 2, 3, 4, 5};
	const auto stageIndex = static_cast<std::uint32_t>(request.Shader.Registration.Stage);
	const bool bLibrary = IsRayTracingShaderStage(request.Shader.Registration.Stage);
	const auto kind = bLibrary ? 6u : stageIndex < std::size(stageKinds) ? stageKinds[stageIndex] : 5u;
	if (version != ((kind << 16u) | expectedVersion))
	{
		throw Diagnostics::Error("DXC emitted the wrong DXIL stage or shader model.");
	}
}

static std::filesystem::path FindDxcPdb(const std::filesystem::path& directory)
{
	std::filesystem::path pdb;
	std::size_t members = 0;
	for (const auto& entry : std::filesystem::directory_iterator(directory))
	{
		RejectReparsePoint(entry.path());
		if (++members > 128)
		{
			throw Diagnostics::Error("DXC shader output exceeds its directory member limit.");
		}
		if (entry.path().extension() == ".pdb")
		{
			if (!pdb.empty())
			{
				throw Diagnostics::Error("DXC produced multiple PDBs for one shader.");
			}
			pdb = entry.path();
		}
	}
	if (pdb.empty())
	{
		throw Diagnostics::Error("DXC did not produce the required full shader PDB.");
	}
	return pdb;
}

static ShaderDebugArtifactSet ReadDxcDebugArtifacts(
    const std::filesystem::path& root,
    const DxcProducer& producer,
    IDxcUtils* dxilReader,
    std::span<const std::uint8_t> bytecode,
    ShaderCompileInvocation invocation,
    std::optional<ShaderCompileInvocation> preprocessing)
{
	const auto& request = producer.Job.Request;
	if (!request.Settings.bEnableDebugInfo)
	{
		return {};
	}
	const bool bDxil = dxilReader != nullptr;
	ShaderDebugArtifactSet debug;
	debug.Invocation = std::move(invocation);
	debug.PreprocessingInvocation = std::move(preprocessing);
	debug.CompilerInputPath = producer.Input;
	debug.Disassembly = bDxil ? DisassembleDxil(bytecode) : DisassembleSpirV(bytecode);
	RejectReparsePoint(root / "preprocessed");
	RejectReparsePoint((root / producer.Preprocessed).parent_path());
	const auto text = ReadCompilerBytes(root / producer.Preprocessed);
	debug.PreprocessedSource.assign(text.begin(), text.end());
	if (bDxil)
	{
		const auto pdbPath = FindDxcPdb((root / producer.Code).parent_path());
		debug.Symbols = ReadCompilerBytes(pdbPath);
		debug.SymbolName = ReadDxilSymbolName(*dxilReader, bytecode, debug.Symbols);
		if (pdbPath.filename() != debug.SymbolName)
		{
			throw Diagnostics::Error("Shader PDB path disagrees with its compiler name.");
		}
	}
	return debug;
}

ShaderCompileResult ReadDxcOutput(const std::filesystem::path& root, const DxcProducer& producer, ShaderCompileInvocation invocation, std::optional<ShaderCompileInvocation> preprocessing)
{
	const auto& request = producer.Job.Request;
	RejectReparsePoint(root);
	RejectReparsePoint(root / "out");
	const auto codePath = root / producer.Code;
	RejectReparsePoint(codePath.parent_path());
	auto bytecode = ReadCompilerBytes(codePath);

	ShaderReflection reflection;
	Microsoft::WRL::ComPtr<IDxcUtils> dxilReader;
	const bool bDxil = IsDxilTarget(request.Target);
	if (bDxil)
	{
		const HRESULT created = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(dxilReader.ReleaseAndGetAddressOf()));
		if (FAILED(created) || !dxilReader)
		{
			throw Diagnostics::Error("DXIL artifact reader is unavailable.");
		}
		ValidateDxilTarget(*dxilReader.Get(), request, bytecode);
		const auto metadata = ReadCompilerBytes(root / producer.Reflection);
		const auto& shader = request.Shader.Registration;
		reflection = IsRayTracingShaderStage(shader.Stage) ? ExtractDxilLibraryReflection(*dxilReader.Get(), metadata, shader.EntryPoint) : ExtractDxilReflection(*dxilReader.Get(), metadata);
	}
	else
	{
		ValidateSpirVTarget(GetShaderNativeTarget(request.Target).ModuleVersion, bytecode);
		reflection = NormalizeAndReflectSpirV(bytecode, request.DescriptorBindingRemaps);
	}

	auto debug = ReadDxcDebugArtifacts(root, producer, bDxil ? dxilReader.Get() : nullptr, bytecode, std::move(invocation), std::move(preprocessing));
	return {.Bytecode = std::move(bytecode), .Reflection = std::move(reflection), .DebugArtifacts = std::move(debug)};
}
