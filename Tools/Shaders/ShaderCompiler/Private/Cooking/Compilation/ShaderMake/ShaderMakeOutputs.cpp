#include "PCH.h"

#include "Cooking/Compilation/ShaderMake/ShaderMakeOutputs.h"
#include "Cooking/Compilation/ShaderMake/ShaderMakeProducer.h"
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
		throw Diagnostics::Error("ShaderMake output is missing or traverses a reparse point.");
	}
}

static std::vector<std::filesystem::path> InspectShaderMakeTree(const std::filesystem::path& root, const std::filesystem::path& expectedCode = {})
{
	RejectReparsePoint(root);
	std::size_t members = 0;
	std::vector<std::filesystem::path> pdbFiles;
	for (std::filesystem::recursive_directory_iterator entry(root), end; entry != end; ++entry)
	{
		RejectReparsePoint(entry->path());
		if (++members > 128u || entry.depth() > 8)
		{
			throw Diagnostics::Error("ShaderMake producer output exceeds its member/depth limit.");
		}
		if (!entry->is_regular_file())
		{
			continue;
		}
		if (entry->file_size() > kMaximumCompilerArtifactBytes)
		{
			throw Diagnostics::Error("ShaderMake producer output exceeds its byte limit.");
		}
		if (expectedCode.empty())
		{
			continue;
		}
		const auto extension = entry->path().extension();
		if (extension == ".dxil" || extension == ".spirv")
		{
			if (entry->path() != expectedCode)
			{
				throw Diagnostics::Error("ShaderMake emitted code outside its declared producer artifact.");
			}
		}
		else if (extension == ".pdb")
		{
			pdbFiles.push_back(entry->path());
		}
	}
	return pdbFiles;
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

static void ValidateSpirVTarget(std::uint32_t expectedVersion, std::span<const std::uint8_t> code)
{
	std::uint32_t header[2]{};
	if (code.size() < sizeof(header))
	{
		throw Diagnostics::Error("ShaderMake emitted a truncated SPIR-V header.");
	}
	std::memcpy(header, code.data(), sizeof(header));
	if (header[0] != 0x07230203u || header[1] != expectedVersion)
	{
		throw Diagnostics::Error("ShaderMake emitted the wrong SPIR-V target version.");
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
		throw Diagnostics::Error("ShaderMake emitted invalid DXIL code.");
	}
	std::uint32_t version = 0;
	std::memcpy(&version, program, sizeof(version));
	constexpr std::uint32_t stageKinds[] = {1, 0, 2, 3, 4, 5};
	const auto stageIndex = static_cast<std::uint32_t>(request.Shader.Registration.Stage);
	const bool bLibrary = IsRayTracingShaderStage(request.Shader.Registration.Stage);
	const auto kind = bLibrary ? 6u : stageIndex < std::size(stageKinds) ? stageKinds[stageIndex] : 5u;
	if (version != ((kind << 16u) | expectedVersion))
	{
		throw Diagnostics::Error("ShaderMake emitted the wrong DXIL stage or shader model.");
	}
}

static void ReadShaderMakePdb(
	std::span<const std::filesystem::path> pdbFiles,
	const std::filesystem::path& expectedParent,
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
	const std::filesystem::path actualParent = pdbFiles.front().parent_path();
	if (actualParent != expectedParent)
	{
		throw Diagnostics::Error("Shader PDB is outside its declared code association.");
	}
	const std::string nativeName = pdbFiles.front().filename().string();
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
    IDxcUtils* dxilReader,
    std::span<const std::uint8_t> bytecode,
    std::span<const std::filesystem::path> pdbFiles,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing)
{
	const auto& request = producer.Job.Request;
	if (!request.Settings.bEnableDebugInfo)
	{
		return {};
	}
	const bool bDxil = dxilReader != nullptr;
	ShaderDebugArtifactSet debug;
	debug.Invocation = invocation;
	debug.PreprocessingInvocation = preprocessing;
	debug.CompilerInputPath = producer.Input;
	debug.Disassembly = bDxil ? DisassembleDxil(bytecode) : DisassembleSpirV(bytecode);
	RejectReparsePoint(root / "preprocessed");
	InspectShaderMakeTree((root / producer.Preprocessed).parent_path());
	const auto text = ReadCompilerBytes(root / producer.Preprocessed);
	debug.PreprocessedSource.assign(text.begin(), text.end());
	if (bDxil)
	{
		ReadShaderMakePdb(pdbFiles, (root / producer.Code).parent_path(), *dxilReader, bytecode, debug);
	}
	return debug;
}

ShaderCompileResult ReadShaderMakeOutput(
    const std::filesystem::path& root,
    const ShaderMakeProducer& producer,
    const std::shared_ptr<const ShaderCompileInvocation>& invocation,
    const std::shared_ptr<const ShaderCompileInvocation>& preprocessing,
    Microsoft::WRL::ComPtr<IDxcUtils>& dxilReader)
{
	const auto& request = producer.Job.Request;
	RejectReparsePoint(root);
	RejectReparsePoint(root / "out");
	const auto codePath = root / producer.Code;
	const auto pdbFiles = InspectShaderMakeTree(codePath.parent_path(), codePath);
	auto bytecode = ReadCompilerBytes(codePath);

	ShaderReflection reflection;
	const bool bDxil = IsDxilTarget(request.Target);
	if (bDxil)
	{
		if (!dxilReader)
		{
			const HRESULT created = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(dxilReader.ReleaseAndGetAddressOf()));
			if (FAILED(created) || !dxilReader)
			{
				throw Diagnostics::Error("DXIL artifact reader is unavailable.");
			}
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

	auto debug = ReadShaderMakeDebugArtifacts(root, producer, bDxil ? dxilReader.Get() : nullptr, bytecode, pdbFiles, invocation, preprocessing);
	return {.Bytecode = std::move(bytecode), .Reflection = std::move(reflection), .DebugArtifacts = std::move(debug)};
}
