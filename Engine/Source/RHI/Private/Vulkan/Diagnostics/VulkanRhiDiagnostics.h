#pragma once

#include <memory>

class RhiDiagnostics;
class VulkanRhi;

std::unique_ptr<RhiDiagnostics> CreateVulkanRhiDiagnostics(VulkanRhi& rhi);
