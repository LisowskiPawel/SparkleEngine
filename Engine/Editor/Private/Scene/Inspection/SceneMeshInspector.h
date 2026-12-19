#pragma once

class EditorTransactionHistory;
struct WorldMeshReadData;

namespace SceneMeshInspector
{
	void Build(const WorldMeshReadData& mesh, EditorTransactionHistory& transactionHistory);
}
