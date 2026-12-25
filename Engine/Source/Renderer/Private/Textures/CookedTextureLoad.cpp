// One texture's journey from file to decoded pixels, kept off the render thread.

#include "PCH.h"
#include "Textures/CookedTextureLoad.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Verify.h"
#include <TaskScheduler.h>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_cookedTextureLoadLogger, "Renderer.CookedTextureLoad");

CookedTextureLoad::CookedTextureLoad(enki::TaskScheduler* io, enki::TaskScheduler* cpu, std::filesystem::path path, std::uint64_t maximumDecodedBytes) :
	m_io(io),
	m_cpu(cpu),
	m_path(std::move(path)),
	m_maximumDecodedBytes(maximumDecodedBytes)
{
}

CookedTextureLoad::~CookedTextureLoad() noexcept
{
	if (m_bSubmitted && !IsSettled())
	{
		Diagnostics::Fatal(g_cookedTextureLoadLogger, __FILE__, __LINE__, "Accepted texture work must be joined before destroying its native argument storage.");
	}
}

void CookedTextureLoad::Start(std::uint32_t admissionIndex)
{
	if (m_bSubmitted)
	{
		throw Diagnostics::Error("Cooked texture load was submitted twice.");
	}
	if (!m_io && !m_cpu)
	{
		m_bSubmitted = true;
		Read();
		Decode();
		return;
	}
	PrepareNativeWork(admissionIndex);
	m_bSubmitted = true;
	m_io->AddPinnedTask(m_read.get());
}

void CookedTextureLoad::PrepareNativeWork(std::uint32_t admissionIndex)
{
	if (!m_io || !m_cpu)
	{
		throw Diagnostics::Error("Texture loading requires both native resources, or neither.");
	}
	const enki::TaskSchedulerConfig ioConfig = m_io->GetConfig();
	const enki::TaskSchedulerConfig cpuConfig = m_cpu->GetConfig();
	if (!ioConfig.numTaskThreadsToCreate || !cpuConfig.numTaskThreadsToCreate)
	{
		throw Diagnostics::Error("Texture loading requires physical native I/O and CPU workers.");
	}
	const std::uint32_t reader = ioConfig.numExternalTaskThreads + 1 + admissionIndex % ioConfig.numTaskThreadsToCreate;
	const std::uint32_t decoder = cpuConfig.numExternalTaskThreads + 1 + admissionIndex % cpuConfig.numTaskThreadsToCreate;
	m_decode = std::make_unique<enki::LambdaPinnedTask>(decoder, [this] { Decode(); });
	m_read = std::make_unique<enki::LambdaPinnedTask>(reader,
	                                                  [this]
	                                                  {
		                                                  Read();
		                                                  m_cpu->AddPinnedTask(m_decode.get());
	                                                  });
}

void CookedTextureLoad::Cancel() noexcept
{
	m_stop.request_stop();
}

void CookedTextureLoad::Read() noexcept
{
	if (m_stop.stop_requested())
	{
		return;
	}
	try
	{
		m_file = ReadCookedTexturePayload(m_path, m_maximumDecodedBytes);
	}
	catch (...)
	{
		m_failure = std::current_exception();
	}
}

void CookedTextureLoad::Decode() noexcept
{
	std::vector<std::uint8_t> bytes = std::move(m_file);
	if (!m_stop.stop_requested() && !m_failure)
	{
		try
		{
			m_texture = DecodeCookedTexture(m_path, std::move(bytes), m_maximumDecodedBytes);
		}
		catch (...)
		{
			m_failure = std::current_exception();
		}
	}
}

bool CookedTextureLoad::IsSettled() const noexcept
{
	if (!m_bSubmitted)
	{
		return false;
	}
	if (!m_io)
	{
		return true;
	}
	// The read submits decoding before its native slot can settle.
	return m_read->GetIsComplete() && m_decode->GetIsComplete();
}

static void WaitForTextureWork(enki::TaskScheduler* scheduler, const enki::ICompletable* work) noexcept
{
	// enkiTS shares one registration index across schedulers on the calling thread.
	const std::uint32_t thread = scheduler->GetThreadNum();
	const bool bRegister = thread == enki::NO_THREAD_NUM;
	if ((bRegister && !scheduler->RegisterExternalTaskThread()) || (!bRegister && thread != 0))
	{
		Diagnostics::Fatal(g_cookedTextureLoadLogger, __FILE__, __LINE__, "Texture teardown requires the scheduler creator or a reserved external registration.");
	}

	scheduler->WaitforTask(work);
	if (bRegister)
	{
		scheduler->DeRegisterExternalTaskThread();
	}
}

void CookedTextureLoad::Join() noexcept
{
	if (m_bSubmitted && m_io && !IsSettled())
	{
		WaitForTextureWork(m_io, m_read.get());
		WaitForTextureWork(m_cpu, m_decode.get());
	}
}

RhiTextureUploadDesc CookedTextureLoad::TakeTexture()
{
	if (!IsSettled())
	{
		throw Diagnostics::Error("Texture result consumed before physical native settlement.");
	}
	if (m_failure)
	{
		std::rethrow_exception(m_failure);
	}
	if (m_stop.stop_requested())
	{
		throw Diagnostics::Error("Texture load cancelled.");
	}
	return std::move(m_texture);
}
