// Starts a child process whose whole process tree stays owned by the parent.

#include "Process/Windows/ChildProcessWindows.h"
#include "Core/Public/Strings/StringUtils.h"

#include <map>
#include <memory>
#include <cstddef>
#include <stdexcept>

namespace Process
{
	static void AppendQuotedArgument(std::wstring& commandLine, std::wstring_view text)
	{
		commandLine.push_back(L'"');
		std::size_t backslashes = 0;
		for (const wchar_t character : text)
		{
			const bool bCharacterMatches = character == L'\\';
			if (bCharacterMatches)
			{
				++backslashes;
				continue;
			}

			commandLine.append(character == L'"' ? backslashes * 2 + 1 : backslashes, L'\\');
			backslashes = 0;
			commandLine.push_back(character);
		}

		commandLine.append(backslashes * 2, L'\\');
		commandLine.push_back(L'"');
	}

	static std::wstring BuildWindowsChildCommandLine(const ChildProcessRequest& request)
	{
		std::wstring commandLine;
		const auto& nativeExecutablePath = request.ExecutablePath.native();
		AppendQuotedArgument(commandLine, nativeExecutablePath);

		for (const std::string& argument : request.Arguments)
		{
			commandLine += L' ';
			const std::wstring argumentWide = Strings::ToWide(argument);
			AppendQuotedArgument(commandLine, argumentWide);
		}

		const bool bNotNpos = commandLine.find(L'\0') != std::wstring::npos;
		if (bNotNpos)
		{
			throw std::invalid_argument("Child process command line contains a NUL.");
		}

		return commandLine;
	}

	static std::wstring BuildChildEnvironment(const std::vector<EnvironmentOverride>& overrides)
	{
		const std::unique_ptr<wchar_t, decltype(&FreeEnvironmentStringsW)> inherited(GetEnvironmentStringsW(), &FreeEnvironmentStringsW);
		Windows::Require(inherited != nullptr, "Failed to read the parent environment");

		const auto compareNames = [](const std::wstring& left, const std::wstring& right) noexcept
		{
			auto* const leftText = left.c_str();
			auto* const rightText = right.c_str();
			const bool bMatches = CompareStringOrdinal(leftText, -1, rightText, -1, TRUE) == CSTR_LESS_THAN;
			return bMatches;
		};

		std::map<std::wstring, std::wstring, decltype(compareNames)> entries(compareNames);
		for (const wchar_t* current = inherited.get(); *current != L'\0';)
		{
			const std::wstring_view entry(current);

			// A drive's working directory has a name starting with '='.
			const std::size_t separator = entry.find(L'=', 1);
			entries.try_emplace(std::wstring(entry.substr(0, separator)), entry);
			current += entry.size() + 1;
		}

		for (const EnvironmentOverride& entry : overrides)
		{
			std::wstring name = Strings::ToWide(entry.Name);
			const std::wstring value = Strings::ToWide(entry.Value);
			const bool bValidName = !name.empty() && name.find(L'=') == std::wstring::npos;
			const bool bContainsNul = name.find(L'\0') != std::wstring::npos || value.find(L'\0') != std::wstring::npos;
			const bool bInvalidVariable = !bValidName || bContainsNul;
			if (bInvalidVariable)
			{
				throw std::invalid_argument("Child environment override contains an invalid name or a NUL.");
			}

			std::wstring assignment = name + L'=' + value;
			entries.insert_or_assign(std::move(name), std::move(assignment));
		}

		std::wstring block;
		for (const auto& [name, assignment] : entries)
		{
			block.append(assignment);
			block.push_back(L'\0');
		}

		// The string's terminator supplies the second NUL.
		return block;
	}

	static void InitializeChildJob(WindowsOwnedProcess& child)
	{
		const auto jobHandle = CreateJobObjectW(nullptr, nullptr);
		child.Job.reset(jobHandle);

		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		const bool bJobConfigured = child.Job && SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits));
		Windows::Require(bJobConfigured, "Failed to establish child process tree ownership");
	}

	Windows::Handle OpenInheritableNullDevice(DWORD access)
	{
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		const auto nullHandle = CreateFileW(L"NUL", access, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		Windows::Handle device = Windows::OwnHandle(nullHandle);
		Windows::Require(device != nullptr, "Failed to open the child null device");
		return device;
	}

	void LaunchOwnedWindowsProcess(const ChildProcessRequest& request, const std::vector<EnvironmentOverride>& overrides, HANDLE output, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		std::wstring commandLine = BuildWindowsChildCommandLine(request);
		std::wstring environment = BuildChildEnvironment(overrides);
		const Windows::Handle input = OpenInheritableNullDevice(GENERIC_READ);
		InitializeChildJob(child);

		SIZE_T bytes = 0;
		InitializeProcThreadAttributeList(nullptr, 2, 0, &bytes);
		Windows::Require(bytes != 0, "Failed to size child process attributes");
		std::vector<std::byte> storage(bytes);
		auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
		Windows::Require(InitializeProcThreadAttributeList(attributes, 2, 0, &bytes) != FALSE, "Failed to initialize child process attributes");
		const std::unique_ptr<_PROC_THREAD_ATTRIBUTE_LIST, decltype(&DeleteProcThreadAttributeList)> clearAttributes(attributes, &DeleteProcThreadAttributeList);

		HANDLE handles[]{input.get(), output};
		HANDLE job = child.Job.get();
		const bool bHandlesAdded = UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles, sizeof(handles), nullptr, nullptr) != FALSE;
		const bool bJobAdded = bHandlesAdded && UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), nullptr, nullptr) != FALSE;
		Windows::Require(bJobAdded, "Failed to configure child process attributes");

		STARTUPINFOEXW startup{};
		startup.StartupInfo.cb = sizeof(startup);
		startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
		startup.StartupInfo.hStdInput = input.get();
		startup.StartupInfo.hStdOutput = output;
		startup.StartupInfo.hStdError = output;
		startup.lpAttributeList = attributes;

		PROCESS_INFORMATION native{};
		const DWORD flags = EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT;
		const wchar_t* directory = request.WorkingDirectory.empty() ? nullptr : request.WorkingDirectory.c_str();
		auto* const commandLineData = commandLine.data();
		auto* const environmentData = environment.data();
		const bool bLaunched = CreateProcessW(nullptr, commandLineData, nullptr, nullptr, TRUE, flags, environmentData, directory, &startup.StartupInfo, &native) != FALSE;
		if (!bLaunched)
		{
			const DWORD error = GetLastError();
			result.bExecutableNotFound = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
			Windows::ThrowError("Failed to launch child process", error);
		}

		child.Process.reset(native.hProcess);
		CloseHandle(native.hThread);
		result.ProcessId = native.dwProcessId;
	}
}
