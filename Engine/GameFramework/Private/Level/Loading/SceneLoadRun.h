#pragma once

#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <stop_token>
#include <string>
#include <vector>

struct enkiTaskScheduler;
struct enkiTaskSchedulerConfig;
struct enkiPinnedTask;
struct enkiCompletionAction;
struct enkiTaskSet;
struct enkiDependency;

namespace Assets
{
	struct SceneLoadCompletion;
	struct SceneLoadWorkState;

	// One admitted scene's native read/decode chains and physical lifetime.
	class SceneLoadRun final
	{
	public:
		SceneLoadRun(enkiTaskScheduler* io, enkiTaskScheduler* cpu, std::stop_token parentStop, std::unique_ptr<SceneLoadWorkState> work);
		~SceneLoadRun() noexcept;
		void Prepare();
		void Submit();
		void Cancel() noexcept;
		bool IsSettled() const noexcept;
		void Join() noexcept;
		SceneLoadCompletion TakeCompletion();

	private:
		struct ResourceWork final
		{
			SceneLoadRun* Owner = nullptr;
			std::size_t Index = 0;
			enkiPinnedTask* Read = nullptr;
			enkiPinnedTask* Decode = nullptr;
			enkiCompletionAction* ReadComplete = nullptr;
			enkiDependency* FinalizationDependency = nullptr;
			std::exception_ptr Failure;
		};

		void PrepareManifestRead(std::uint32_t worker);
		void PrepareFinalizer(std::uint32_t worker);
		void PrepareResourceWork(const enkiTaskSchedulerConfig& ioConfig, const enkiTaskSchedulerConfig& cpuConfig);
		void PrepareFinalizationGate();
		void ReleaseFinalizationGate() noexcept;
		void ReleaseResourceWork() noexcept;
		bool IsCancelled() const noexcept;
		void ReadResources(ResourceWork& item) noexcept;
		void DecodeResources(ResourceWork& item) noexcept;
		void Finalize() noexcept;
		std::string DescribeFailure() const;
		static void Read(void* argument) noexcept;
		static void Decode(void* argument) noexcept;
		static void Handoff(void* argument, std::uint32_t) noexcept;
		void ReadManifest() noexcept;
		static void ReadSceneManifest(void* argument) noexcept;
		static void BeginResources(void* argument, std::uint32_t) noexcept;
		static void Finish(void* argument) noexcept;
		static void AdmitFinalizer(std::uint32_t, std::uint32_t, std::uint32_t, void* argument) noexcept;

		enkiTaskScheduler* m_io;
		enkiTaskScheduler* m_cpu;
		std::stop_token m_parentStop;
		std::stop_source m_stop;
		std::unique_ptr<SceneLoadWorkState> m_work;
		std::vector<ResourceWork> m_items;
		std::exception_ptr m_manifestFailure;
		std::exception_ptr m_finalFailure;
		enkiPinnedTask* m_readManifest = nullptr;
		enkiCompletionAction* m_manifestComplete = nullptr;
		enkiPinnedTask* m_finalizer = nullptr;
		enkiTaskSet* m_finalizeGate = nullptr;
		bool m_bSubmitted = false;
	};
}
