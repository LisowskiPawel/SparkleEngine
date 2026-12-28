// Marks the symbols Platform exports to the modules that link it.

#pragma once

#ifdef SPARKLE_PLATFORM_EXPORTS
  #define SPARKLE_PLATFORM_API __declspec(dllexport)
#else
  #define SPARKLE_PLATFORM_API __declspec(dllimport)
#endif
