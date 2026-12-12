#include "PCH.h"

#include "Core/Public/Files/FileSetCommit.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Environment/EnvironmentVariables.h"
#include "Core/Public/Identifiers/Uuid.h"
#include "Core/Public/Strings/StringUtils.h"

#include <Windows.h>
#include <utility>

namespace Files
{
	enum class CommitState : LONG
	{
		Preparing,
		Replacing,
		Accepted,
		CanceledBeforeReplacement,
		CanceledDuringReplacement
	};

	struct FileSetCommit::Mapping final
	{
		HANDLE handle = nullptr;
		volatile LONG* state = nullptr;

		~Mapping()
		{
			if (state)
			{
				UnmapViewOfFile(const_cast<LONG*>(state));
			}
			if (handle)
			{
				CloseHandle(handle);
			}
		}

		void Map()
		{
			state = static_cast<LONG*>(MapViewOfFile(handle, FILE_MAP_WRITE, 0, 0, sizeof(LONG)));
			if (!state)
			{
				throw Diagnostics::Error("Could not map cook publication control.");
			}
		}

		CommitState Change(CommitState next, CommitState expected) const noexcept
		{
			return static_cast<CommitState>(InterlockedCompareExchange(state, static_cast<LONG>(next), static_cast<LONG>(expected)));
		}
	};

	static std::wstring MappingName(const std::string& name)
	{
		return L"Local\\Sparkle.FileSetCommit-" + Strings::ToWide(name);
	}

	FileSetCommit::FileSetCommit() :
	    m_name(Identifiers::CreateUuidV4String()),
	    m_mapping(std::make_unique<Mapping>())
	{
		const auto name = MappingName(m_name);
		m_mapping->handle = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(LONG), name.c_str());
		const bool bMappingOpened = m_mapping->handle != nullptr;
		const bool bMappingExists = bMappingOpened && GetLastError() == ERROR_ALREADY_EXISTS;
		if (!bMappingOpened || bMappingExists)
		{
			throw Diagnostics::Error("Could not create cook publication control.");
		}
		m_mapping->Map();
	}

	FileSetCommit::FileSetCommit(std::string name) :
	    m_name(std::move(name)),
	    m_mapping(std::make_unique<Mapping>())
	{
		if (!Identifiers::IsUuidV4String(m_name))
		{
			throw Diagnostics::Error("Invalid cook publication control name.");
		}
		const auto mappingName = MappingName(m_name);
		m_mapping->handle = OpenFileMappingW(FILE_MAP_WRITE, FALSE, mappingName.c_str());
		if (!m_mapping->handle)
		{
			throw Diagnostics::Error("Could not open cook publication control.");
		}
		m_mapping->Map();
	}

	FileSetCommit::~FileSetCommit() = default;

	std::unique_ptr<FileSetCommit> FileSetCommit::OpenFromEnvironment()
	{
		std::string name;
		if (!Environment::TryGetVariable(FileSetCommitVariable, name))
		{
			return {};
		}
		return std::unique_ptr<FileSetCommit>(new FileSetCommit(std::move(name)));
	}

	bool FileSetCommit::RequestStop() noexcept
	{
		const auto state = m_mapping->Change(CommitState::CanceledBeforeReplacement, CommitState::Preparing);
		const bool bWasPreparing = state == CommitState::Preparing;
		const bool bAlreadyCanceled = state == CommitState::CanceledBeforeReplacement;
		if (bWasPreparing || bAlreadyCanceled)
		{
			return true;
		}
		m_mapping->Change(CommitState::CanceledDuringReplacement, CommitState::Replacing);
		return false;
	}

	bool FileSetCommit::Begin() noexcept
	{
		return m_mapping->Change(CommitState::Replacing, CommitState::Preparing) == CommitState::Preparing;
	}

	bool FileSetCommit::Accept() noexcept
	{
		return m_mapping->Change(CommitState::Accepted, CommitState::Replacing) == CommitState::Replacing;
	}

	bool FileSetCommit::IsCanceled() const noexcept
	{
		const auto state = m_mapping->Change(CommitState::Preparing, CommitState::Preparing);
		return state == CommitState::CanceledBeforeReplacement || state == CommitState::CanceledDuringReplacement;
	}
}
