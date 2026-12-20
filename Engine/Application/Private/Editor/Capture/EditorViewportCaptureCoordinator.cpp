#include "Editor/Capture/EditorViewportCaptureCoordinator.h"

#include "Assets/Public/Workspace/ProductUserStatePaths.h"
#include "Editor/Capture/ViewportCaptureWriter.h"
#include "Renderer.h"
#include "RHI/Public/Capture/RhiCaptureService.h"

#include <chrono>
#include <exception>
#include <utility>

std::optional<ConsoleOutputRecord> EditorViewportCaptureCoordinator::Request(Renderer& renderer)
{
	if (m_capture || m_write.valid())
	{
		return ConsoleOutputRecord{ConsoleCommandSeverity::Error, "Viewport capture is already in progress."};
	}

	const auto admission = renderer.RequestViewportCapture({});
	if (admission.Status != ViewportCaptureAdmissionStatus::Accepted)
	{
		const char* reason = admission.Status == ViewportCaptureAdmissionStatus::Full ? "Render request capacity is full." : "Render owner is closed.";
		return ConsoleOutputRecord{ConsoleCommandSeverity::Error, reason};
	}

	m_capture = admission.Id;
	return std::nullopt;
}

std::optional<ConsoleOutputRecord> EditorViewportCaptureCoordinator::Update(Renderer& renderer, std::stop_token stop)
{
	try
	{
		if (m_capture)
		{
			RhiCaptureReadback readback;
			if (renderer.TryTakeViewportCapture(m_capture, readback))
			{
				m_capture = {};
				if (!readback.Result)
				{
					return ConsoleOutputRecord{ConsoleCommandSeverity::Error, std::move(readback.Result.FailureReason)};
				}

				const auto& root = Filesystem::GetProductUserStatePaths().CapturesRoot;
				const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
				auto path = root / ("Viewport_" + std::to_string(stamp) + ".bmp");
				m_write = std::async(std::launch::async, ViewportCaptureWriter::Write, std::move(readback), std::move(path), stop);
			}
		}

		const bool bWritten = m_write.valid() && m_write.wait_for(std::chrono::seconds::zero()) == std::future_status::ready;
		return bWritten ? std::optional{m_write.get()} : std::nullopt;
	}
	catch (const std::exception& error)
	{
		return ConsoleOutputRecord{ConsoleCommandSeverity::Error, error.what()};
	}
}
