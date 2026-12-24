#include "Process/Windows/ChildProcessWindows.h"
#include "Strings/StringUtils.h"

#include <map>
#include <memory>
#include <cstddef>
#include <stdexcept>

namespace Process
{
	static constexpr DWORD ProcessTerminationTimeoutMilliseconds = 5'000;

	static DWORD RemainingTerminationBudget(ULONGLONG deadline) noexcept
	{
		const auto now = GetTickCount64();
		return now < deadline ? static_cast<DWORD>(deadline - now) : 0;
	}

	static DWORD WaitForProcessExit(HANDLE process, ULONGLONG deadline) noexcept
	{
		const DWORD state = WaitForSingleObject(process, RemainingTerminationBudget(deadline));
		if (state == WAIT_OBJECT_0)
		{
			return ERROR_SUCCESS;
		}
		return state == WAIT_FAILED ? GetLastError() : ERROR_TIMEOUT;
	}

	static DWORD WaitForJobMember(DWORD processId, ULONGLONG deadline) noexcept
	{
		const Windows::Handle process(OpenProcess(SYNCHRONIZE, FALSE, processId));
		if (!process)
		{
			const DWORD error = GetLastError();
			return error == ERROR_INVALID_PARAMETER ? ERROR_SUCCESS : error;
		}
		// A recycled PID can cause a conservative timeout. Its previous process object is already gone.
		return WaitForProcessExit(process.get(), deadline);
	}

	static DWORD WaitForJobExit(const WindowsOwnedProcess& child, ULONGLONG deadline) noexcept
	{
		ULONG settledProcesses = 1;
		const DWORD rootId = GetProcessId(child.Process.get());
		for (;;)
		{
			JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
			if (!QueryInformationJobObject(child.Job.get(), JobObjectBasicAccountingInformation, &accounting, sizeof(accounting), nullptr))
			{
				return GetLastError();
			}
			// Job accounting can reach zero before a process object signals. Require a wait for each admission.
			const bool bJobEmpty = accounting.ActiveProcesses == 0;
			const bool bAllProcessesSettled = accounting.TotalProcesses == settledProcesses;
			if (bJobEmpty && bAllProcessesSettled)
			{
				return ERROR_SUCCESS;
			}

			const DWORD budget = RemainingTerminationBudget(deadline);
			if (budget == 0)
			{
				return ERROR_TIMEOUT;
			}
			DWORD message = 0;
			ULONG_PTR key = 0;
			OVERLAPPED* data = nullptr;
			if (!GetQueuedCompletionStatus(child.JobCompletion.get(), &message, &key, &data, budget))
			{
				const DWORD error = GetLastError();
				return error == WAIT_TIMEOUT ? ERROR_TIMEOUT : error;
			}
			if (message != JOB_OBJECT_MSG_NEW_PROCESS)
			{
				continue;
			}
			const auto processId = static_cast<DWORD>(reinterpret_cast<ULONG_PTR>(data));
			if (processId == rootId)
			{
				continue;
			}
			const DWORD status = WaitForJobMember(processId, deadline);
			if (status != ERROR_SUCCESS)
			{
				return status;
			}
			++settledProcesses;
		}
	}

	static DWORD SettleWindowsProcessTree(const WindowsOwnedProcess& child) noexcept
	{
		const auto deadline = GetTickCount64() + ProcessTerminationTimeoutMilliseconds;
		if (!TerminateJobObject(child.Job.get(), 1))
		{
			return GetLastError();
		}
		const DWORD rootExit = WaitForProcessExit(child.Process.get(), deadline);
		return rootExit == ERROR_SUCCESS ? WaitForJobExit(child, deadline) : rootExit;
	}

	bool TerminateOwnedWindowsProcess(WindowsOwnedProcess& child) noexcept
	{
		if (child.TerminationError == ERROR_IO_PENDING)
		{
			child.TerminationError = SettleWindowsProcessTree(child);
		}
		return child.TerminationError == ERROR_SUCCESS;
	}

	static void AppendQuotedArgument(std::wstring& commandLine, std::wstring_view text)
	{
		commandLine.push_back(L'"');
		std::size_t backslashes = 0;
		for (const wchar_t character : text)
		{
			if (character == L'\\')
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
		AppendQuotedArgument(commandLine, request.ExecutablePath.native());
		for (const auto& argument : request.Arguments)
		{
			commandLine += L' ';
			AppendQuotedArgument(commandLine, Strings::ToWide(argument));
		}
		if (commandLine.find(L'\0') != std::wstring::npos)
		{
			throw std::invalid_argument("Child process command line contains a NUL.");
		}
		return commandLine;
	}

	static std::wstring BuildChildEnvironment(const std::vector<EnvironmentOverride>& overrides)
	{
		if (overrides.empty())
		{
			return {};
		}
		const std::unique_ptr<wchar_t, decltype(&FreeEnvironmentStringsW)> inherited(GetEnvironmentStringsW(), &FreeEnvironmentStringsW);
		RequireWindowsProcessOperation(static_cast<bool>(inherited), "Failed to read the parent environment");
		const auto compareNames = [](const std::wstring& left, const std::wstring& right) noexcept
		{
			return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_LESS_THAN;
		};
		std::map<std::wstring, std::wstring, decltype(compareNames)> entries(compareNames);
		for (const wchar_t* current = inherited.get(); *current != L'\0';)
		{
			const std::wstring_view entry(current);
			// A drive's working directory has a name starting with '='.
			const auto separator = entry.find(L'=', 1);
			entries.try_emplace(std::wstring(entry.substr(0, separator)), entry);
			current += entry.size() + 1;
		}

		for (const auto& entry : overrides)
		{
			auto name = Strings::ToWide(entry.Name);
			const auto value = Strings::ToWide(entry.Value);
			const bool bValidName = !name.empty() && name.find(L'=') == std::wstring::npos;
			const bool bContainsNul = name.find(L'\0') != std::wstring::npos || value.find(L'\0') != std::wstring::npos;
			if (!bValidName || bContainsNul)
			{
				throw std::invalid_argument("Child environment override contains an invalid name or a NUL.");
			}
			auto assignment = name + L'=' + value;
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
		child.Job.reset(CreateJobObjectW(nullptr, nullptr));
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		const bool bJobConfigured = child.Job && SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits));
		RequireWindowsProcessOperation(bJobConfigured, "Failed to establish child process tree ownership");
		child.JobCompletion.reset(CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1));
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT port{child.Job.get(), child.JobCompletion.get()};
		const bool bCompletionAssociated = child.JobCompletion && SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &port, sizeof(port));
		RequireWindowsProcessOperation(bCompletionAssociated, "Failed to observe child process tree completion");
	}

	static Windows::Handle InheritChildInput()
	{
		const HANDLE parentInput = GetStdHandle(STD_INPUT_HANDLE);
		HANDLE childInput = nullptr;
		if (parentInput != nullptr && parentInput != INVALID_HANDLE_VALUE)
		{
			const HANDLE current = GetCurrentProcess();
			const bool bInherited = DuplicateHandle(current, parentInput, current, &childInput, 0, TRUE, DUPLICATE_SAME_ACCESS) != FALSE;
			RequireWindowsProcessOperation(bInherited, "Failed to inherit child input");
			return Windows::Handle(childInput);
		}
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		auto input = Windows::OwnHandle(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		RequireWindowsProcessOperation(static_cast<bool>(input), "Failed to open child input");
		return input;
	}

	void LaunchOwnedWindowsProcess(const ChildProcessRequest& request, const std::vector<EnvironmentOverride>& overrides, HANDLE output, WindowsOwnedProcess& child, ChildProcessResult& result)
	{
		auto commandLine = BuildWindowsChildCommandLine(request);
		auto environment = BuildChildEnvironment(overrides);
		const auto input = InheritChildInput();
		InitializeChildJob(child);

		SIZE_T bytes = 0;
		InitializeProcThreadAttributeList(nullptr, 2, 0, &bytes);
		RequireWindowsProcessOperation(bytes != 0, "Failed to size child process attributes");
		std::vector<std::byte> storage(bytes);
		auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
		RequireWindowsProcessOperation(InitializeProcThreadAttributeList(attributes, 2, 0, &bytes) != FALSE, "Failed to initialize child process attributes");
		const std::unique_ptr<_PROC_THREAD_ATTRIBUTE_LIST, decltype(&DeleteProcThreadAttributeList)> clearAttributes(attributes, &DeleteProcThreadAttributeList);
		HANDLE handles[]{input.get(), output};
		HANDLE job = child.Job.get();
		const bool bHandlesAdded = UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles, sizeof(handles), nullptr, nullptr) != FALSE;
		const bool bJobAdded = bHandlesAdded && UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), nullptr, nullptr) != FALSE;
		RequireWindowsProcessOperation(bJobAdded, "Failed to configure child process attributes");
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
		auto* environmentBlock = environment.empty() ? nullptr : environment.data();
		const bool bLaunched = CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE, flags, environmentBlock, directory, &startup.StartupInfo, &native) != FALSE;
		if (!bLaunched)
		{
			const DWORD error = GetLastError();
			result.bExecutableNotFound = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
			ThrowWindowsProcessError("Failed to launch child process", error);
		}
		child.Process.reset(native.hProcess);
		CloseHandle(native.hThread);
		result.ProcessId = native.dwProcessId;
	}
}
