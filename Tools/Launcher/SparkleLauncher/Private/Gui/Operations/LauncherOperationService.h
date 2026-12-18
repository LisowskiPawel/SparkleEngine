#pragma once

#include "Gui/Operations/LauncherOperationRequest.h"
#include "SparkleLauncher/OperationModel.h"

#include <functional>
#include <memory>
#include <string_view>

namespace SparkleLauncher
{
	class LauncherOperationService final
	{
	public:
		using StartCallback = std::function<void()>;
		using OutputCallback = std::function<void(std::string_view)>;
		using CompletionCallback = std::function<void(OperationRecord)>;

		LauncherOperationService();
		~LauncherOperationService();

		LauncherOperationService(const LauncherOperationService&) = delete;
		LauncherOperationService& operator=(const LauncherOperationService&) = delete;

		void Launch(LauncherOperationRequest request, StartCallback startCallback, OutputCallback outputCallback, CompletionCallback completionCallback);
		bool Cancel(std::string_view runId);

	private:
		struct Implementation;
		std::unique_ptr<Implementation> m_implementation;
	};
}
