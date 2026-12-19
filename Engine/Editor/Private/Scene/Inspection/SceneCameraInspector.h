#pragma once

class EditorTransactionHistory;
struct WorldCameraReadData;

namespace SceneCameraInspector
{
	void Build(const WorldCameraReadData& camera, EditorTransactionHistory& transactionHistory);
}
