// Marks the symbols the GameFramework module exports.

#pragma once

#ifdef SPARKLE_GAMEFRAMEWORK_EXPORTS
  #define SPARKLE_GAMEFRAMEWORK_API __declspec(dllexport)
#else
  #define SPARKLE_GAMEFRAMEWORK_API __declspec(dllimport)
#endif
