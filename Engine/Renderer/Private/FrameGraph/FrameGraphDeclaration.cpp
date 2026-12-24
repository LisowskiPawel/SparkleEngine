#include "FrameGraph/FrameGraph.h"

#include <cassert>
#include <string>
#include <utility>

static std::string FormatPassEventScopeLabel(FrameGraphPassIndex passIndex, std::string_view passName, EFrameGraphPassKind passKind)
{
	std::string label{"FrameGraph/"};
	label += FrameGraphPassKindToString(passKind);
	label += "/";
	label += std::to_string(passIndex);
	label += "/";
	label.append(passName.begin(), passName.end());
	return label;
}

void FrameGraph::AddPass(
    std::string_view name,
    EFrameGraphPassKind kind,
    EFrameGraphQueuePreference queuePreference,
    SetupCallback setup,
    ExecuteCallback execute,
    FrameGraphPassExecutionModel executionModel,
    std::function<void()> prepare)
{
	assert(IsQueuePreferenceCompatible(kind, queuePreference));
	std::vector<PassResourceDeclaration> declarations;
	PassResourceBuilder builder(declarations);
	setup(builder);

	const auto passIndex = static_cast<FrameGraphPassIndex>(m_compiledPlan.passes.size());
	m_compiledPlan.passes.push_back(
	    FrameGraphPassNode{
	        .index = passIndex,
	        .passName = std::string(name),
	        .kind = kind,
	        .queuePreference = queuePreference,
	        .eventScopeLabel = FormatPassEventScopeLabel(passIndex, name, kind),
	        .declarations = std::move(declarations),
	        .executionModel = executionModel,
	        .execute = std::move(execute),
	        .prepare = std::move(prepare)});
}

void FrameGraph::BeginFrame()
{
	// Recording has joined before the next frame; GPU-owned resources remain in this graph generation.
	m_compiledPlan.Clear();
	m_allocatedParameterInstances.clear();
}

void FrameGraph::PreparePasses()
{
	for (const FrameGraphPassNode& pass : m_compiledPlan.passes)
	{
		if (pass.bAlive && pass.prepare)
		{
			pass.prepare();
		}
	}
}
