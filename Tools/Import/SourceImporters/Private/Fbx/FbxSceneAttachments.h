#pragma once

#include <span>

struct aiScene;
struct AssimpSceneNode;
struct ImportedScene;

void ImportFbxSceneAttachments(const aiScene& source, std::span<const AssimpSceneNode> nodes, float sourceMetersPerUnit, ImportedScene& scene);
