#include "PCH.h"
#include "Cooking/Publication/ShaderDebugArtifactWriter.h"

#include "Compiler/ShaderSourceMountTable.h"
#include "Assets/Public/Workspace/WorkspacePaths.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Paths/ExecutablePaths.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Hash/Sha256Hash.h"
#include "Core/Public/Json/JsonInputAdmission.h"
#include "Core/Public/Paths/PathUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <optional>

static constexpr std::size_t MaximumSourceReceiptBytes = 32u * 1024u * 1024u;
static constexpr std::array<std::string_view, 6> SourceReceiptIdentityKeys{"product", "profile", "variant", "revision", "sourceInputsSha256", "executableSha256"};

static nlohmann::json ParseSourceReceipt(std::string_view receipt)
{
	Json::InputAdmission admission(receipt, MaximumSourceReceiptBytes);
	std::size_t memberCount = 0;
	bool bSourceFiles = false;
	bool bScalarField = false;
	auto identity = nlohmann::json::parse(
	    receipt,
	    [&](int depth, nlohmann::json::parse_event_t event, nlohmann::json& value)
	    {
		    using Event = nlohmann::json::parse_event_t;
		    admission.ReadEvent(depth, event);
		    if (event == Event::key)
		    {
			    const auto& key = value.get_ref<const std::string&>();
			    if (depth == 1)
			    {
				    bSourceFiles = key == "sourceFiles";
				    bScalarField = std::ranges::find(SourceReceiptIdentityKeys, key) != SourceReceiptIdentityKeys.end();
				    return (bSourceFiles || bScalarField) && admission.ReadKey(depth, key);
			    }
			    const bool bMemberField = key == "Path" || key == "Sha256";
			    const bool bInSourceMember = bSourceFiles && depth == 3;
			    bScalarField = bInSourceMember && bMemberField;
			    return bScalarField && admission.ReadKey(depth, key);
		    }
		    const bool bContainer = event == Event::object_start || event == Event::array_start;
		    const bool bInSourceMember = bSourceFiles && depth == 3;
		    const bool bIdentityField = depth == 1 || bInSourceMember;
		    const bool bInvalidContainer = bContainer && bScalarField;
		    if (bInvalidContainer && bIdentityField)
		    {
			    throw Diagnostics::Error("Source receipt identity and file fields require scalar values.");
		    }
		    const bool bSourceFilesField = bSourceFiles && depth == 1;
		    if (bSourceFilesField && event == Event::object_start)
		    {
			    throw Diagnostics::Error("Source receipt membership must be an array.");
		    }
		    const bool bSourceFilesEntry = bSourceFiles && depth == 2;
		    const bool bNewEntry = bContainer || event == Event::value;
		    if (bSourceFilesEntry && bNewEntry)
		    {
			    if (event != Event::object_start || ++memberCount > 65'536)
			    {
				    throw Diagnostics::Error("Source receipt has an invalid member or exceeds its membership limit.");
			    }
		    }
		    return true;
	    });

	const auto& sourceFiles = identity.at("sourceFiles");
	if (!sourceFiles.is_array() || memberCount == 0)
	{
		throw Diagnostics::Error("Compiler source receipt has no bounded membership array.");
	}
	return identity;
}

static nlohmann::json ReadSourceReceipt(std::string_view executableHash)
{
	const auto path = Filesystem::GetExecutableDirectory() / "gpu-crash-product.json";
	std::string error;
	std::string receipt;
	if (!Files::TryReadAllText(path, receipt, error, MaximumSourceReceiptBytes))
	{
		throw Diagnostics::Error("Diagnostic shader export requires this compiler's complete source receipt.");
	}

	auto identity = ParseSourceReceipt(receipt);
	for (const auto key : SourceReceiptIdentityKeys)
	{
		if (identity.at(std::string(key)).get_ref<const std::string&>().empty())
		{
			throw Diagnostics::Error("Compiler source identity is incomplete.");
		}
	}
	if (identity.at("executableSha256").get_ref<const std::string&>() != executableHash)
	{
		throw Diagnostics::Error("Compiler source receipt does not identify this executable.");
	}

	return identity;
}

static std::filesystem::path ResolveReceiptMember(const std::filesystem::path& root, const std::string& name)
{
	const bool bHasInvalidCharacters = name.find(':') != std::string::npos || name.find('\0') != std::string::npos;
	if (name.empty() || bHasInvalidCharacters)
	{
		throw Diagnostics::Error("Source receipt escapes the workspace.");
	}
	const std::filesystem::path relative = Strings::ToWide(name);
	const auto normalized = relative.lexically_normal();
	const auto source = root / relative;
	const bool bRootedOrEmpty = relative.has_root_path() || normalized.empty();
	const bool bRelativeMember = !bRootedOrEmpty && *normalized.begin() != "..";
	if (!bRelativeMember || !Paths::IsUnderRoot(source, root))
	{
		throw Diagnostics::Error("Source receipt escapes the workspace.");
	}
	return source;
}

void ShaderDebugArtifactWriter::RecordSourceCandidate(std::string_view executableHash)
try
{
	auto identity = ReadSourceReceipt(executableHash);
	const auto& root = Filesystem::GetWorkspaceRootPath();
	for (const auto& file : identity.at("sourceFiles"))
	{
		const auto& name = file.at("Path").get_ref<const std::string&>();
		const auto source = ResolveReceiptMember(root, name);
		const auto& hash = file.at("Sha256");
		const auto expected = hash.is_null() ? std::nullopt : std::make_optional(hash.get<std::string>());
		if (!m_sourceFileHashes.emplace(Paths::MakePathKey(source), expected).second)
		{
			throw Diagnostics::Error("Source receipt repeats a path.");
		}
		const bool bChanged = expected ? Hash::Sha256Hex(source) != *expected : std::filesystem::exists(source);
		if (bChanged)
		{
			throw Diagnostics::Error("Source changed since the diagnostic compiler build; rebuild the candidate.");
		}
	}
	identity.erase("sourceFiles");
	WriteText("product-receipt.json", identity.dump());
}
catch (const nlohmann::json::exception&)
{
	throw Diagnostics::Error("Compiler source receipt has invalid JSON, member types or numeric range.");
}

void ShaderDebugArtifactWriter::VerifyCapturedSource(std::string_view virtualPath, std::string_view hash) const
{
	const auto path = ShaderSourceMountTable::WorkspaceMounts().ResolvePhysicalPath(virtualPath);
	const auto source = m_sourceFileHashes.find(Paths::MakePathKey(path));
	if (source == m_sourceFileHashes.end() || source->second != hash)
	{
		throw Diagnostics::Error("Captured shader source does not belong to the diagnostic source candidate.");
	}
}
