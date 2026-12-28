// Includes Vulkan with the Windows surface support that presentation needs.

#pragma once

#ifndef VK_USE_PLATFORM_WIN32_KHR
  #define VK_USE_PLATFORM_WIN32_KHR 1
#endif

#include <vulkan/vulkan.h>
