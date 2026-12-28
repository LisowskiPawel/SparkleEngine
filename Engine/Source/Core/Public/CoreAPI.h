// Marks the symbols Core exports to the modules that link it.

#pragma once

#ifdef SPARKLE_CORE_EXPORTS
  #define SPARKLE_CORE_API __declspec(dllexport)
#else
  #define SPARKLE_CORE_API __declspec(dllimport)
#endif
