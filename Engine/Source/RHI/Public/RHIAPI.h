// Marks the functions that the RHI module exports.

#pragma once

#ifdef SPARKLE_RHI_EXPORTS
  #define SPARKLE_RHI_API __declspec(dllexport)
#else
  #define SPARKLE_RHI_API __declspec(dllimport)
#endif
