#include "Process/Windows/ChildProcessWindows.h"
#include "Strings/StringUtils.h"

#include <boost/process/v2/environment.hpp>
#include <boost/scope/scope_exit.hpp>
#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace Process
{
	namespace ChildProcess = boost::process::v2;
	static constexpr DWORD ProcessTerminationTimeoutMilliseconds = 5'000;

	static DWORD SettleWindowsProcessTree(const WindowsOwnedProcess& child) noexcept
	{
		const ULONGLONG deadline = GetTickCount64() + ProcessTerminationTimeoutMilliseconds;
		if (!TerminateJobObject(child.Job.get(), 1))
		{
			return GetLastError();
		}
		const ULONGLONG beforeRootWait = GetTickCount64();
		const DWORD rootBudget = beforeRootWait < deadline ? static_cast<DWORD>(deadline - beforeRootWait) : 0;
		const DWORD rootWait = WaitForSingleObject(child.Process.get(), rootBudget);
		if (rootWait != WAIT_OBJECT_0)
		{
			return rootWait == WAIT_FAILED ? GetLastError() : ERROR_TIMEOUT;
		}
		while (true)
		{
			const ULONGLONG now = GetTickCount64();
			if (now >= deadline)
			{
				return ERROR_TIMEOUT;
			}
			DWORD message = 0;
			ULONG_PTR key = 0;
			OVERLAPPED* data = nullptr;
			const DWORD remaining = static_cast<DWORD>(deadline - now);
			if (!GetQueuedCompletionStatus(child.JobCompletion.get(), &message, &key, &data, remaining))
			{
				const DWORD error = GetLastError();
				return error == WAIT_TIMEOUT ? ERROR_TIMEOUT : error;
			}
			if (message == JOB_OBJECT_MSG_ACTIVE_PROCESS_ZERO)
			{
				JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
				const bool bAccountingRead = QueryInformationJobObject(child.Job.get(), JobObjectBasicAccountingInformation, &accounting, sizeof(accounting), nullptr) != FALSE;
				if (!bAccountingRead)
				{
					return GetLastError();
				}
				if (accounting.ActiveProcesses == 0)
				{
					return ERROR_SUCCESS;
				}
			}
		}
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

	static ChildProcess::process_environment BuildChildEnvironment(const std::vector<EnvironmentOverride>& overrides)
	{
		std::vector<ChildProcess::environment::key_value_pair> values;
		for (auto entry : ChildProcess::environment::current())
		{
			values.emplace_back(entry);
		}
		for (const EnvironmentOverride& overrideValue : overrides)
		{
			ChildProcess::environment::key_value_pair value(std::pair{overrideValue.Name, overrideValue.Value});
			const auto key = value.key();
			std::erase_if(values, [&key](const auto& entry) { return entry.key() == key; });
			values.push_back(std::move(value));
		}
		return ChildProcess::process_environment(values);
	}

	static Process::ChildProcessStartFailure ClassifyStartFailure(DWORD code) noexcept
	{
		switch (code)
		{
			case ERROR_FILE_NOT_FOUND:
			case ERROR_PATH_NOT_FOUND:
				return Process::ChildProcessStartFailure::ExecutableNotFound;
			case ERROR_ACCESS_DENIED:
				return Process::ChildProcessStartFailure::AccessDenied;
			case ERROR_ACCESS_DISABLED_BY_POLICY:
			case ERROR_ACCESS_DISABLED_NO_SAFER_UI_BY_POLICY:
				return Process::ChildProcessStartFailure::BlockedByPolicy;
			default:
				return Process::ChildProcessStartFailure::OperatingSystemError;
		}
	}

	static void InitializeChildJob(WindowsOwnedProcess& child)
	{
		child.Job.reset(CreateJobObjectW(nullptr, nullptr));
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
		limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		const bool bJobConfigured = child.Job && SetInformationJobObject(child.Job.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits));
		if (!bJobConfigured)
		{
			ThrowWindowsProcessError("Failed to establish child process tree ownership");
		}
		child.JobCompletion.reset(CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 1));
		JOBOBJECT_ASSOCIATE_COMPLETION_PORT port{child.Job.get(), child.JobCompletion.get()};
		const bool bCompletionAssociated = child.JobCompletion && SetInformationJobObject(child.Job.get(), JobObjectAssociateCompletionPortInformation, &port, sizeof(port));
		if (!bCompletionAssociated)
		{
			ThrowWindowsProcessError("Failed to observe child process tree completion");
		}
	}

	static Windows::Handle InheritChildInput()
	{
		const HANDLE parentInput = GetStdHandle(STD_INPUT_HANDLE);
		HANDLE childInput = nullptr;
		if (Windows::HandleTraits::is_allocated(parentInput))
		{
			if (!DuplicateHandle(GetCurrentProcess(), parentInput, GetCurrentProcess(), &childInput, 0, TRUE, DUPLICATE_SAME_ACCESS))
			{
				ThrowWindowsProcessError("Failed to inherit child input");
			}
			return Windows::Handle(childInput);
		}
		SECURITY_ATTRIBUTES inheritable{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
		Windows::Handle input(CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
		if (!input)
		{
			ThrowWindowsProcessError("Failed to open child input");
		}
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
		if (bytes == 0)
		{
			ThrowWindowsProcessError("Failed to size child process attributes");
		}
		std::vector<std::byte> storage(bytes);
		auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
		if (!InitializeProcThreadAttributeList(attributes, 2, 0, &bytes))
		{
			ThrowWindowsProcessError("Failed to initialize child process attributes");
		}
		const boost::scope::scope_exit clearAttributes([attributes] { DeleteProcThreadAttributeList(attributes); });
		HANDLE handles[]{input.get(), output};
		HANDLE job = child.Job.get();
		const bool bHandlesAdded = UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles, sizeof(handles), nullptr, nullptr) != FALSE;
		const bool bJobAdded = bHandlesAdded && UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), nullptr, nullptr) != FALSE;
		if (!bJobAdded)
		{
			ThrowWindowsProcessError("Failed to configure child process attributes");
		}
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
		const bool bLaunched = CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE, flags, environment.unicode_env.data(), directory, &startup.StartupInfo, &native) != FALSE;
		if (!bLaunched)
		{
			const DWORD error = GetLastError();
			result.StartFailure = ClassifyStartFailure(error);
			ThrowWindowsProcessError("Failed to launch child process", error);
		}
		child.Process.reset(native.hProcess);
		CloseHandle(native.hThread);
		result.bLaunched = true;
		result.ProcessId = native.dwProcessId;
	}
}
