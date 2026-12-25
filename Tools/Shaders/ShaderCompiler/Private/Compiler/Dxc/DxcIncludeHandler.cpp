// Resolves a compile's includes from the cook's consistent sources and tracks which files the shader depends on.

#include "Compiler/Dxc/DxcIncludeHandler.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>

DxcIncludeHandler::DxcIncludeHandler(IDxcUtils& utils, ShaderSourceSnapshot& sources) :
	m_utils(&utils),
	m_sources(sources)
{
}

HRESULT DxcIncludeHandler::LoadSource(LPCWSTR filename, IDxcBlob** source)
{
	std::string path = Strings::ToNarrow(filename);
	std::ranges::replace(path, '\\', '/');
	// DXC marks rooted includes as relative to the current directory.
	if (path.starts_with("./"))
	{
		path.erase(0, 1);
	}
	try
	{
		const std::string& text = m_sources.Read(path);
		Microsoft::WRL::ComPtr<IDxcBlobEncoding> blob;
		const HRESULT created = m_utils->CreateBlobFromPinned(text.data(), static_cast<UINT32>(text.size()), DXC_CP_UTF8, &blob);
		*source = blob.Detach();
		m_dependencies.insert(std::move(path));
		return created;
	}
	catch (const Diagnostics::Error&)
	{
		// DXC tries the including directory first and reports the include when no candidate exists.
		return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
	}
}
