#include "PCH.h"

#include "Cooking/Compilation/ShaderMake/ShaderMakeOutputs.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeProducer.h"
#include "Compiler/Dxil/DxilDebugArtifacts.h"
#include "Compiler/Dxil/DxilReflectionExtractor.h"
#include "Compiler/Slang/SlangReflection.h"
#include "Compiler/SpirV/SpirVBindingNormalizer.h"
#include "Compiler/SpirV/SpirVDisassembler.h"
#include "Compiler/SpirV/SpirVReflectionExtractor.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"

#include <Windows.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstring>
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
		throw Diagnostics::Error("ShaderMake output is missing or traverses a reparse point.");
	}
}

static void ValidateShaderMakeTree(const std::filesystem::path& root)
{
	RejectReparsePoint(root);
	std::size_t members = 0;
	for (std::filesystem::recursive_directory_iterator entry(root), end; entry != end; ++entry)
	{
		RejectReparsePoint(entry->path());
		if (++members > 128u || entry.depth() > 8)
		{
			throw Diagnostics::Error("ShaderMake producer output exceeds its member/depth limit.");
		}
		if (entry->is_regular_file() && entry->file_size() > kMaximumCompilerArtifactBytes)
		{
			throw Diagnostics::Error("ShaderMake producer output exceeds its byte limit.");
		}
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
		throw Diagnostics::Error("ShaderMake emitted an empty required artifact.");
	}
	return bytes;
}

static void ValidateTarget(IDxcUtils& utils, const ShaderCompileRequest& request, std::span<const std::uint8_t> code)
{
	if (IsSpirVTarget(request.Target))
	{
		std::uint32_t header[2]{};
		if (code.size() < sizeof(header))
		{
			throw Diagnostics::Error("ShaderMake emitted a truncated SPIR-V header.");
		}
		std::memcpy(header, code.data(), sizeof(header));
		const std::uint32_t minor = request.Target == ShaderTarget::SpirV14 ? 4u : request.Target == ShaderTarget::SpirV15 ? 5u : 6u;
		if (header[0] != 0x07230203u || header[1] != (0x10000u | (minor << 8u)))
		{
			throw Diagnostics::Error("ShaderMake emitted the wrong SPIR-V target version.");
		}
		return;
	}
	const DxcBuffer buffer{.Ptr = code.data(), .Size = code.size(), .Encoding = 0};
	void* program = nullptr;
	UINT32 size = 0;
	const HRESULT status = utils.GetDxilContainerPart(&buffer, DXC_PART_DXIL, &program, &size);
	const bool bPartAvailable = SUCCEEDED(status) && program;
	if (!bPartAvailable || size < sizeof(std::uint32_t))
	{
		throw Diagnostics::Error("ShaderMake emitted invalid DXIL code.");
	}
	std::uint32_t version = 0;
	std::memcpy(&version, program, sizeof(version));
	const auto targetMinor = static_cast<std::uint32_t>(std::string_view(GetShaderTargetName(request.Target)).back() - '0');
	const std::uint32_t kind = request.UnitKind == ShaderCompileUnitKind::Library ? 6u
	    : request.Stage == ShaderStage::Vertex                                    ? 1u
	    : request.Stage == ShaderStage::Pixel                                     ? 0u
	    : request.Stage == ShaderStage::Geometry                                  ? 2u
	    : request.Stage == ShaderStage::Hull                                      ? 3u
	    : request.Stage == ShaderStage::Domain                                    ? 4u
	                                                                              : 5u;
	if (version != ((kind << 16u) | 0x60u | targetMinor))
	{
		throw Diagnostics::Error("ShaderMake emitted the wrong DXIL stage or shader model.");
	}
}

static std::vector<std::filesystem::path> InspectShaderMakeArtifacts(const std::filesystem::path& outputDirectory, const std::filesystem::path& expectedCodePath)
{
	std::vector<std::filesystem::path> codeFiles;
	std::vector<std::filesystem::path> pdbFiles;
	for (const auto& file : std::filesystem::recursive_directory_iterator(outputDirectory))
	{
		if (!file.is_regular_file())
		{
			continue;
		}
		const std::filesystem::path extension = file.path().extension();
		if (extension == ".dxil" || extension == ".spirv")
		{
			codeFiles.push_back(file.path());
		}
		const bool bAssociatedPdb = extension == ".unknown" && file.path().parent_path().extension() == ".pdb";
		if (extension == ".pdb" || bAssociatedPdb)
		{
			pdbFiles.push_back(file.path());
		}
	}
	if (codeFiles.size() != 1u || codeFiles.front() != expectedCodePath)
	{
		throw Diagnostics::Error("ShaderMake did not emit exactly the declared producer code artifact.");
	}
	return pdbFiles;
}

static ShaderReflection ReadShaderMakeReflection(const std::filesystem::path& root, const ShaderMakeProducer& producer, IDxcUtils& utils, std::span<const std::uint8_t> bytecode)
{
	const auto& request = producer.Job.Request;
	if (!IsDxilTarget(request.Target))
	{
		return ExtractSpirVReflection(bytecode, request.Stage);
	}

	const auto metadata = ReadCompilerBytes(root / producer.Reflection);
	if (producer.Job.BackendName == "slang")
	{
		const std::string_view text(reinterpret_cast<const char*>(metadata.data()), metadata.size());
		return ReadSlangReflection(text, request.Stage, request.EntryPoint);
	}
	return request.UnitKind == ShaderCompileUnitKind::Library ? ExtractDxilLibraryReflection(utils, metadata, request.EntryPoint) : ExtractDxilReflection(utils, metadata, request.Stage);
}

static void ReadShaderMakePdb(
    std::span<const std::filesystem::path> pdbFiles,
    const std::filesystem::path& expectedParent,
    bool bContainer,
    IDxcUtils& utils,
    std::span<const std::uint8_t> bytecode,
    ShaderDebugArtifactSet& debug)
{
	if (pdbFiles.size() != 1u)
	{
		throw Diagnostics::Error("ShaderMake did not provide exactly one full shader PDB; verify the SDK debug support and its Windows path-length limit.");
	}
	auto bytes = ReadCompilerBytes(pdbFiles.front());
	auto name = ReadDxilSymbolName(utils, bytecode, bytes);
	const std::filesystem::path actualParent = bContainer ? pdbFiles.front().parent_path().parent_path() : pdbFiles.front().parent_path();
	if (actualParent != expectedParent)
	{
		throw Diagnostics::Error("Shader PDB is outside its declared code association.");
	}
	const std::string nativeName = bContainer ? pdbFiles.front().parent_path().filename().string() : pdbFiles.front().filename().string();
	if (nativeName != name)
	{
		throw Diagnostics::Error("Shader PDB path disagrees with its compiler name.");
	}
	debug.SymbolName = std::move(name);
	debug.Symbols = std::move(bytes);
}

static ShaderDebugArtifactSet ReadShaderMakeDebugArtifacts(
    const std::filesystem::path& root,
    const ShaderMakeProducer& producer,
    IDxcUtils& utils,
    std::span<const std::uint8_t> bytecode,
    std::span<const std::filesystem::path> pdbFiles,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing)
{
	const auto& request = producer.Job.Request;
	if (!request.bEnableDebugInfo)
	{
		return {};
	}
	const bool bDxil = IsDxilTarget(request.Target);
	const bool bSlang = producer.Job.BackendName == "slang";
	ShaderDebugArtifactSet debug;
	debug.Invocation = invocation;
	debug.PreprocessingInvocation = preprocessing;
	debug.CompilerInputPath = producer.Input;
	debug.Disassembly = bDxil ? DisassembleDxil(bytecode) : DisassembleSpirV(bytecode);
	if (!bSlang)
	{
		RejectReparsePoint(root / "preprocessed");
		ValidateShaderMakeTree((root / producer.Preprocessed).parent_path());
		const auto text = ReadCompilerBytes(root / producer.Preprocessed);
		debug.PreprocessedSource.assign(text.begin(), text.end());
	}
	if (bDxil)
	{
		ReadShaderMakePdb(pdbFiles, root / producer.Symbols, bSlang, utils, bytecode, debug);
	}
	return debug;
}

ShaderCompileResult ReadShaderMakeOutput(
    const std::filesystem::path& root,
    const ShaderMakeProducer& producer,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing)
{
	const ShaderCompileJob& job = producer.Job;
	const ShaderCompileRequest& request = job.Request;
	const std::filesystem::path outputDirectory = root / "out" / producer.Name;
	RejectReparsePoint(root);
	RejectReparsePoint(root / "out");
	ValidateShaderMakeTree(outputDirectory);
	const std::filesystem::path codePath = root / producer.Code;
	const auto pdbFiles = InspectShaderMakeArtifacts(outputDirectory, codePath);
	std::vector<std::uint8_t> bytecode = ReadCompilerBytes(codePath);
	Microsoft::WRL::ComPtr<IDxcUtils> utils;
	const HRESULT createStatus = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(utils.ReleaseAndGetAddressOf()));
	if (FAILED(createStatus) || !utils)
	{
		throw Diagnostics::Error("DXIL artifact reader is unavailable.");
	}
	ValidateTarget(*utils.Get(), request, bytecode);
	if (!IsDxilTarget(request.Target))
	{
		NormalizeSpirVBindings(bytecode, request.DescriptorBindingRemaps);
	}

	auto reflection = ReadShaderMakeReflection(root, producer, *utils.Get(), bytecode);
	auto debug = ReadShaderMakeDebugArtifacts(root, producer, *utils.Get(), bytecode, pdbFiles, invocation, preprocessing);

	return {
	    .ShaderType = request.ShaderType,
	    .Target = request.Target,
	    .InputHash = job.InputHash,
	    .Bytecode = std::move(bytecode),
	    .Reflection = std::move(reflection),
	    .DebugArtifacts = std::move(debug)};
}
